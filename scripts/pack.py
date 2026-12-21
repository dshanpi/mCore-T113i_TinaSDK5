#!/usr/bin/env python3
"""Build a TEST PLUS image in a NEW directory using the vendor pack tools.

Keeps the verified D320 boot0/U-Boot, UART0 environment and NAND partition map.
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

import struct
import subprocess
import sys


BASE_SHA = 'ee47f0908fb8d4b462c6fc9876d916f0becaefb702cb430f0cd3d623ae3e4b02'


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
    require(len(primary) == 26, 'Unexpected D320 primary component count')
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
    src, sdk, out = map(lambda p: Path(p).resolve(), sys.argv[1:])
    bsp = src / 'inputs/bsp'
    root = (out/'rootfs.ubifs').read_bytes()
    require(struct.unpack_from('<I',root)[0]==0x06101831,'UBIFS magic')
    io,leb,count,maximum=struct.unpack_from('<IIII',root,32)
    require((io,leb,maximum)==(4096,258048,375) and len(root)==count*leb and count<maximum,'UBIFS size')
    target=out/'pack'
    target.mkdir()
    for f in bsp.iterdir():
        (target/f.name).write_bytes(f.read_bytes())
    (target/'rootfs-ubifs.fex').write_bytes(root)
    tool = sdk/'tools/pack/pctools/linux/eDragonEx'
    command([tool/'dragon','image.cfg','sys_partition.fex'],target,dict(os.environ,PATH=str(tool)+':'+os.environ['PATH']),'dragon.log')
    image=target/'T113i_D320_KVM_Display_R2.img'
    rows=image_rows(image.read_bytes())
    require([[r['name'],r['main'],r['sub']] for r in rows]==json.loads((bsp/'layout.json').read_text()),'D320 layout')
    new=by_name(rows)
    for n,data in new.items():
        if n not in ('rootfs-ubifs.fex','Vrootfs-ubifs.fex'):
            require(data==(bsp/n).read_bytes(),'changed '+n)
    require(new['rootfs-ubifs.fex']==root,'rootfs mismatch')
    for n in ('boot-resource.fex','env.fex','boot.fex','rootfs-ubifs.fex'):
        require(struct.unpack('<I',new['V'+n])[0]==sum32(new[n]),'checksum '+n)
    kernel,dtb,_=boot_parts(new['boot.fex'])
    require(sha(kernel)=='c446b6034e7c446514b631d38df646b52f57c5c2d10d237e9192087504fceec6','D320 kernel')
    require(dtb==toc(new['boot_package.fex'])['dtb']==new['sunxi.fex'] and sha(dtb)=='ae1a723b6af04698c1099d79686d0bd28f38d2f83626d82b2fb2f1408d9bfe86','D320 dtb')
    info=json.loads((out/'audit.json').read_text())
    info.update(sha256=sha(image.read_bytes()),bytes=image.stat().st_size,kernel=sha(kernel),dtb=sha(dtb),rootfs=sha(root),
                unchanged_from_d320_except_rootfs_and_checksum=True,components=len(rows),ubifs_lebs=count,checksums_passed=True)
    (out/'image-verification.json').write_text(json.dumps(info,indent=2)+'\n')
    print(image.name,info['sha256'],info['bytes'])

if __name__=='__main__':
    main()
