#!/usr/bin/env python3
"""Build a TEST PLUS image in a NEW directory using the vendor pack tools.

Keeps the verified R6 boot0/U-Boot, UART0 environment and NAND partition map.
Does not install an overlay, alter the SDK, or access a device. Rootfs privacy
and runtime checks are separate from these container/component checks.
"""
import argparse
import array
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import tarfile

BASE_SHA = '2f3d07d7ccc882d3dc64ff09e4f46655ef004eb4cd199e99ddc1182643d1d169'


def require(value, message):
    if not value:
        raise ValueError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def image_rows(data):
    require(data[:8] == b'IMAGEWTY', 'Not an IMAGEWTY image')
    require(struct.unpack_from('<I', data, 8)[0] == 0x300, 'Unsupported image version')
    require(struct.unpack_from('<Q', data, 24)[0] == len(data), 'Image length mismatch')
    stride, count, start = struct.unpack_from('<III', data, 0x38)
    require(stride == 1024 and start >= 96 and 0 < count < 512, 'Invalid component table')
    rows = []
    for i in range(count):
        pos = start + i * stride
        main = data[pos + 8:pos + 16].decode('ascii')
        sub = data[pos + 16:pos + 32].rstrip(b'\0').decode('ascii')
        name = data[pos + 36:pos + 292].split(b'\0', 1)[0].decode('ascii')
        require(re.fullmatch(r'[A-Za-z0-9_.-]+', name), 'Unsafe component name')
        allocated, length, offset = struct.unpack_from('<QQQ', data, pos + 0x124)
        require(length <= allocated and offset >= start + stride * count
                and offset + allocated <= len(data), 'Invalid component: ' + name)
        rows.append({'name': name, 'main': main, 'sub': sub,
                     'data': data[offset:offset + length]})
    return rows


def by_name(rows):
    result = {}
    for row in rows:
        if row['name'] in result:
            require(result[row['name']] == row['data'], 'Different duplicate component')
        result[row['name']] = row['data']
    return result


def toc(data):
    require(data[:16].rstrip(b'\0') == b'sunxi-package'
            and data[60:64] == b'MIE;', 'Invalid boot package')
    count, length = struct.unpack_from('<II', data, 32)
    require(length == len(data) and 0 < count < 32, 'Invalid boot package length')
    result = {}
    for i in range(count):
        pos = 64 + i * 368
        name = data[pos:pos + 64].split(b'\0', 1)[0].decode('ascii')
        offset, size = struct.unpack_from('<II', data, pos + 64)
        require(name not in result and 64 + count * 368 <= offset
                and offset + size <= length, 'Invalid TOC entry')
        result[name] = data[offset:offset + size]
    return result


def boot_parts(data):
    require(data[:8] == b'ANDROID!' and len(data) > 1660, 'Invalid Android boot')
    ks, ka, rs, ra, ss, sa, ta, page, version, osv = struct.unpack_from('<10I', data, 8)
    require(rs == ss == osv == 0 and version == 2 and page == 2048,
            'Unsupported boot layout')
    require(struct.unpack_from('<IQI', data, 1632) == (0, 0, 1660), 'Unexpected recovery header')
    ds, da = struct.unpack_from('<IQ', data, 1648)
    offset = page + (ks + page - 1) // page * page
    require(ks and ds and offset + ds <= len(data), 'Truncated boot image')
    layout = (ka, ra, sa, ta, page, version, osv, da)
    return data[page:page + ks], data[offset:offset + ds], layout


def check_dtb(data):
    require(len(data) >= 40 and struct.unpack_from('>I', data)[0] == 0xd00dfeed,
            'Invalid DTB magic')
    require(struct.unpack_from('>I', data, 4)[0] <= len(data), 'Truncated DTB')


def sum32(data):
    words = array.array('I', data + b'\0' * (-len(data) % 4))
    if sys.byteorder != 'little':
        words.byteswap()
    return sum(words) & 0xffffffff


def command(args, cwd, env, log):
    with (cwd / log).open('wb') as output:
        p = subprocess.run([str(a) for a in args], cwd=cwd, env=env,
                           stdout=output, stderr=subprocess.STDOUT)
    require(p.returncode == 0, 'Tool failed; see ' + str(cwd / log))


def make_image_cfg(rows, base, image_name):
    # dragon appends partition data/checksum records from sys_partition.fex.
    primary = []
    for row in rows:
        if row['main'] == 'RFSFAT16':
            break
        primary.append(row)
    require(len(primary) == 26, 'Unexpected R6 primary component count')
    values = struct.unpack_from('<5I', base, 0x24)
    version = struct.unpack_from('<I', base, 0x14)[0]
    lines = ['[DIR_DEF]', 'INPUT_DIR = "."', '', '[FILELIST]']
    lines.extend('{filename="%s", maintype="%s", subtype="%s",},' %
                 (r['name'], r['main'], r['sub']) for r in primary)
    lines += ['', '[IMAGE_CFG]', 'version = 0x%x' % version,
              'pid = 0x%x' % values[0], 'vid = 0x%x' % values[1],
              'hardwareid = 0x%x' % values[2], 'firmwareid = 0x%x' % values[3],
              'filelist = FILELIST', 'encrypt = 0', 'imagename = ' + image_name]
    return '\n'.join(lines) + '\n'


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--base-image', required=True, type=Path)
    p.add_argument('--sdk', required=True, type=Path)
    p.add_argument('--output-dir', required=True, type=Path)
    p.add_argument('--kernel', type=Path)
    p.add_argument('--kernel-dtb', type=Path)
    p.add_argument('--uboot-dtb', type=Path)
    p.add_argument('--rootfs', type=Path)
    p.add_argument('--vmlinux', type=Path)
    p.add_argument('--image-name', default='T113i_TEST_PLUS_D320_MIPI_R1.img')
    p.add_argument('--roundtrip', action='store_true', help='Repack unchanged R6 for tool verification')
    args = p.parse_args()
    sdk, out = args.sdk.resolve(), args.output_dir.resolve()
    require(not out.exists(), 'Output directory must not exist')
    require(sdk not in out.parents and out != sdk, 'Output must be outside the original SDK')
    require(re.fullmatch(r'[A-Za-z0-9_.-]+\.img', args.image_name), 'Unsafe image name')
    replacements = (args.kernel, args.kernel_dtb, args.uboot_dtb, args.rootfs, args.vmlinux)
    require(not any(replacements) if args.roundtrip else all(replacements),
            'Provide all five build inputs, or --roundtrip with none')
    args.base_image = args.base_image.resolve()
    base = args.base_image.read_bytes()
    require(sha(base) == BASE_SHA, 'Base is not the verified TEST PLUS R6 image')
    rows = image_rows(base)
    old = by_name(rows)
    oldtoc = toc(old['boot_package.fex'])
    require(set(oldtoc) == {'u-boot', 'optee', 'dtb'}, 'Unexpected TOC layout')
    require(oldtoc['u-boot'] == old['u-boot.fex'] and oldtoc['dtb'] == old['sunxi.fex'],
            'R6 boot package and standalone components disagree')
    out.mkdir(parents=True)
    for name, data in old.items():
        (out / name).write_bytes(data)
    env = dict(os.environ)
    tool = sdk / 'tools/pack/pctools/linux'
    env['PATH'] = str(tool / 'eDragonEx') + os.pathsep + str(tool / 'mod_update') + os.pathsep + env.get('PATH', '')
    inputs = {}
    if not args.roundtrip:
        kernel, kdtb, udtb, rootfs = (x.resolve().read_bytes() for x in replacements[:4])
        check_dtb(kdtb)
        check_dtb(udtb)
        require(kernel[0x24:0x28] == b'\x18\x28\x6f\x01', 'Not an ARM zImage')
        require(struct.unpack_from('<I', rootfs)[0] == 0x06101831, 'Not UBIFS')
        minio, leb, count, maximum = struct.unpack_from('<IIII', rootfs, 32)
        require((minio, leb, maximum) == (4096, 258048, 375)
                and len(rootfs) == count * leb and count < maximum, 'Wrong W25N02KV UBIFS geometry')
        (out / 'kernel.zImage').write_bytes(kernel)
        (out / 'kernel.dtb').write_bytes(kdtb)
        (out / 'sunxi.fex').write_bytes(udtb)
        (out / 'rootfs-ubifs.fex').write_bytes(rootfs)
        (out / 'optee.fex').write_bytes(oldtoc['optee'])
        oldkernel, olddtb, layout = boot_parts(old['boot.fex'])
        ka, ra, sa, ta, page, version, osv, da = layout
        require(not old['boot.fex'][64:576].rstrip(b'\0')
                and not old['boot.fex'][608:1632].rstrip(b'\0'), 'Unexpected command line')
        base_addr = 0x40000000
        command([sys.executable, tool / 'android/mkbootimg',
                 '--kernel', out / 'kernel.zImage', '--dtb', out / 'kernel.dtb',
                 '--board', old['boot.fex'][48:64].rstrip(b'\0').decode('ascii'),
                 '--base', hex(base_addr), '--kernel_offset', hex(ka - base_addr),
                 '--ramdisk_offset', hex(ra - base_addr), '--second_offset', hex(sa - base_addr),
                 '--tags_offset', hex(ta - base_addr), '--dtb_offset', hex(da - base_addr),
                 '--pagesize', str(page), '--header_version', str(version),
                 '-o', out / 'boot.fex'], out, env, 'mkbootimg.log')
        require(boot_parts((out / 'boot.fex').read_bytes()) == (kernel, kdtb, layout),
                'New boot image does not match inputs/load addresses')
        require((out / 'boot.fex').stat().st_size < 20160 * 512, 'Boot exceeds existing partition')
        # No credentials/signing requested: -pack is the same unencrypted TOC
        # construction used by this R6 image; keeps the original U-Boot/optee.
        (out / 'boot_package.cfg').write_bytes(
            b'[package]\r\nitem=u-boot, u-boot.fex\r\nitem=optee, optee.fex\r\nitem=dtb, sunxi.fex\r\n')
        command([tool / 'openssl/dragonsecboot', '-pack', 'boot_package.cfg'],
                out, env, 'boot-package.log')
        newtoc = toc((out / 'boot_package.fex').read_bytes())
        require(newtoc == {'u-boot': oldtoc['u-boot'], 'optee': oldtoc['optee'], 'dtb': udtb},
                'Boot package altered U-Boot/optee or wrong DTB')
        require((out / 'boot_package.fex').stat().st_size < 2 * 1024 * 1024,
                'Boot package exceeds reserved size')
        # vmlinux.fex is a debug-only tar.bz2; do not ship an obsolete ELF.
        with tarfile.open(out / 'vmlinux.fex', 'w:bz2') as tar:
            tar.add(args.vmlinux.resolve(), arcname='vmlinux')
        inputs = {name: {'sha256': sha(data), 'bytes': len(data)} for name, data in
                  [('kernel', kernel), ('kernel_dtb', kdtb), ('uboot_dtb', udtb), ('rootfs', rootfs)]}
    (out / 'image.cfg').write_text(make_image_cfg(rows, base, args.image_name), encoding='ascii')
    command([tool / 'eDragonEx/dragon', 'image.cfg', 'sys_partition.fex'],
            out, env, 'dragon.log')
    image = out / args.image_name
    new = image.read_bytes()
    newrows = image_rows(new)
    require([(x['name'], x['main'], x['sub']) for x in rows] ==
            [(x['name'], x['main'], x['sub']) for x in newrows], 'Container item metadata changed')
    newdata = by_name(newrows)
    changed = {name for name in old if old[name] != newdata[name]}
    allowed = set() if args.roundtrip else {
        'sunxi.fex', 'boot_package.fex', 'boot.fex', 'Vboot.fex',
        'rootfs-ubifs.fex', 'Vrootfs-ubifs.fex', 'vmlinux.fex'}
    require(changed <= allowed, 'Unexpected modified components: ' + ', '.join(changed - allowed))
    for name in ('boot-resource.fex', 'env.fex', 'boot.fex', 'rootfs-ubifs.fex'):
        require(struct.unpack('<I', newdata['V' + name])[0] == sum32(newdata[name]),
                'Invalid checksum: ' + name)
    for name in ('boot0_nand.fex', 'boot0_sdcard.fex', 'u-boot.fex', 'env.fex',
                 'config.fex', 'sys_config.fex', 'sys_partition.fex', 'sunxi_mbr.fex',
                 'sunxi_gpt.fex', 'dlinfo.fex'):
        require(newdata[name] == old[name], 'Protected R6 component changed: ' + name)
    report = {'base_sha256': sha(base), 'image': image.name, 'image_bytes': len(new),
              'image_sha256': sha(new), 'roundtrip': args.roundtrip,
              'byte_identical_to_base': new == base, 'changed_components': sorted(changed),
              'inputs': inputs, 'protected_boot_storage_components_unchanged': True,
              'checksums_passed': True, 'rootfs_content_privacy_audit': 'separate check required',
              'flashed': False, 'booted': False,
              'components': {n: {'sha256': sha(d), 'bytes': len(d)} for n, d in newdata.items()}}
    (out / 'pack-verification.json').write_text(json.dumps(report, indent=2) + '\n')
    (out / 'SHA256SUMS').write_text(sha(new) + '  ' + image.name + '\n')
    print(json.dumps({k: v for k, v in report.items() if k != 'components'}, indent=2))


if __name__ == '__main__':
    main()
