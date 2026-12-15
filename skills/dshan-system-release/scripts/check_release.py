#!/usr/bin/env python3
"""Check paired system Release metadata and, with --assets, real public files.

No network, extraction or device operations. Output never prints matching secrets.
"""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import posixpath
import re
import tarfile
import sys
import xml.etree.ElementTree as ET


SHA256 = re.compile(r'^[0-9a-f]{64}$')
COMMIT = re.compile(r'^[0-9a-f]{40}$')
SECRET = re.compile(
    rb'-----BEGIN (?:RSA |EC |OPENSSH |ENCRYPTED )?PRIVATE KEY-----\s+[A-Za-z0-9+/=]{32,}'
    rb'|\bgh[pousr]_[A-Za-z0-9]{30,}'
    rb'|\bgithub_pat_[A-Za-z0-9_]{30,}'
    rb'|Authorization\s*:\s*Bearer\s+[A-Za-z0-9_.-]{32,}', re.I)
PRIVATE_SUFFIXES = {'.pk8', '.p7b', '.p12', '.pfx', '.der', '.pem', '.key'}
PRIVATE_PARTS = {'t113-mfi', 't113-pairing', 't113-pair', '.ssh', '.env'}


class GateError(Exception):
    pass


def require(condition, message):
    if not condition:
        raise GateError(message)


def safe_name(name):
    return isinstance(name, str) and bool(name) and not name.startswith('/') and '\\' not in name and ':' not in name and all(p not in {'', '.', '..'} for p in name.split('/')) and not any(ord(c) < 32 or ord(c) == 127 for c in name)


def load(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def sha(path):
    digest = hashlib.sha256()
    with path.open('rb') as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b''):
            digest.update(chunk)
    return digest.hexdigest()


def has_private_path(name):
    path = PurePosixPath(name)
    return path.suffix.lower() in PRIVATE_SUFFIXES or bool(set(path.parts) & PRIVATE_PARTS) or '/var/lib/bluetooth/' in '/' + name


def metadata(data):
    require(data.get('schema_version') == 1, 'unsupported schema_version')
    require(re.fullmatch(r'[\w.-]+/[\w.-]+', data.get('repository', '')), 'missing repository')
    require(re.fullmatch(r'[A-Za-z0-9][A-Za-z0-9._-]*', data.get('tag', '')), 'invalid tag')
    require(data.get('channel') in {'prerelease', 'stable'}, 'invalid channel')
    require(isinstance(data.get('hardware'), (str, dict)) and bool(data['hardware']), 'missing hardware')
    require(COMMIT.fullmatch(data.get('source_commit', '')), 'source_commit must be fixed')
    require(data.get('docs_url', '').startswith('https://'), 'missing docs_url')
    require(data.get('private_assets_included') is False, 'private assets cannot be public')
    require(isinstance(data.get('known_limitations'), list), 'known_limitations must be recorded')
    base = data.get('base_sdk', {})
    for field in ['name', 'version', 'acquisition', 'manifest']:
        require(isinstance(base.get(field), str) and base[field].strip(), 'base_sdk missing ' + field)
    require(safe_name(base['manifest']), 'unsafe SDK manifest path')
    require(SHA256.fullmatch(base.get('manifest_sha256', '')), 'missing SDK component manifest digest')
    names = []
    for role in ['image', 'sdk']:
        asset = data.get(role, {})
        require(safe_name(asset.get('file')), 'invalid ' + role + ' filename')
        require(SHA256.fullmatch(asset.get('sha256', '')), 'missing ' + role + ' digest')
        require(type(asset.get('bytes')) is int and asset['bytes'] > 0, 'invalid ' + role + ' size')
        names.append(asset['file'])
    for field in ['instructions', 'image_verification', 'hardware_verification']:
        require(safe_name(data.get(field)), 'missing or unsafe ' + field)
        names.append(data[field])
    require(len(names) == len(set(names)), 'different assets cannot share one file')


def inspect_sdk(path, release):
    with tarfile.open(path, 'r:*') as archive:
        members = archive.getmembers()
        files = {}
        for member in members:
            name = member.name.rstrip('/')
            require(safe_name(name), 'unsafe archive path')
            require(name not in files, 'duplicate archive member: ' + name)
            files[name] = member
            require(not has_private_path(name), 'private asset path in SDK: ' + name)
            if member.issym() or member.islnk():
                target = member.linkname
                resolved = posixpath.normpath(posixpath.join(posixpath.dirname(name) if member.issym() else '', target))
                require(not target.startswith('/') and '\\' not in target and safe_name(resolved), 'unsafe SDK link: ' + name)
            elif member.isfile():
                require(member.size <= 128 * 1024 * 1024, 'unexpected oversized SDK member: ' + name)
                content = archive.extractfile(member).read()
                require(not SECRET.search(content), 'private credential signature in SDK: ' + name)
            else:
                require(member.isdir(), 'unsupported SDK member: ' + name)
        pair_names = [name for name in files if PurePosixPath(name).name == 'SDK-PAIRING.json']
        require(len(pair_names) == 1, 'SDK needs exactly one SDK-PAIRING.json')
        pair_name = pair_names[0]
        require(files[pair_name].isfile(), 'SDK pairing must be a regular file')
        pair = json.loads(archive.extractfile(files[pair_name]).read())
        for field, expected in [('schema_version', 1), ('release_tag', release['tag']), ('source_commit', release['source_commit']), ('image_sha256', release['image']['sha256']), ('base_sdk', release['base_sdk'])]:
            require(pair.get(field) == expected, 'SDK pairing mismatch: ' + field)
        base = release['base_sdk']
        prefix = posixpath.dirname(pair_name)
        name = posixpath.join(prefix, base['manifest']) if prefix else base['manifest']
        require(name in files and files[name].isfile(), 'SDK component manifest missing')
        raw = archive.extractfile(files[name]).read()
        require(hashlib.sha256(raw).hexdigest() == base['manifest_sha256'], 'SDK component manifest mismatch')
        projects = ET.fromstring(raw).findall('.//project')
        require(projects and all(COMMIT.fullmatch(p.get('revision', '')) for p in projects), 'SDK component revisions are not fixed')

        def sdk_file(relative, nonempty=True):
            require(safe_name(relative), 'unsafe SDK development entry')
            full = posixpath.join(prefix, relative) if prefix else relative
            require(full in files and files[full].isfile() and (not nonempty or files[full].size > 0), 'SDK development file missing: ' + relative)
            return archive.extractfile(files[full]).read()

        sdk_file(pair.get('build_instructions', 'GETTING_STARTED.md'))
        sdk_file(pair.get('apply_script', 'scripts/apply_overlay.sh'))
        difference_root = pair.get('difference_root', 'overlay')
        require(safe_name(difference_root), 'invalid difference_root')
        overlay_checksums = sdk_file(pair.get('difference_manifest', 'meta/overlay.sha256')).decode('utf-8').splitlines()
        require(overlay_checksums, 'SDK has no recorded source differences')
        seen = set()
        for line in overlay_checksums:
            match = re.fullmatch(r'([0-9a-f]{64})  (.+)', line)
            require(match, 'invalid SDK difference checksums')
            relative = match[2][2:] if match[2].startswith('./') else match[2]
            require(safe_name(relative) and relative not in seen, 'invalid SDK difference path')
            seen.add(relative)
            content = sdk_file(posixpath.join(difference_root, relative), nonempty=False)
            require(hashlib.sha256(content).hexdigest() == match[1], 'SDK difference checksum mismatch: ' + relative)


def check_assets(root, data):
    require(root.is_dir() and not root.is_symlink(), 'invalid release directory')
    actual = {}
    for path in root.rglob('*'):
        require(not path.is_symlink() and not getattr(path, 'is_junction', lambda: False)(), 'linked release path')
        if path.is_file():
            name = path.relative_to(root).as_posix()
            require(safe_name(name), 'unsafe asset name')
            require(not has_private_path(name), 'private release asset: ' + name)
            actual[name] = path
    require('SHA256SUMS' in actual and 'release.json' in actual, 'missing release.json or SHA256SUMS')
    require(load(actual['release.json']) == data, 'repository and asset release.json differ')
    checksums = {}
    for line in actual['SHA256SUMS'].read_text(encoding='utf-8-sig').splitlines():
        match = re.fullmatch(r'([0-9a-f]{64})  (.+)', line)
        require(match and safe_name(match[2]) and match[2] not in checksums, 'invalid or duplicate checksum entry')
        checksums[match[2]] = match[1]
    require(set(checksums) == set(actual) - {'SHA256SUMS'}, 'SHA256SUMS must cover exactly all other assets')
    for name, digest in checksums.items():
        require(sha(actual[name]) == digest, 'checksum mismatch: ' + name)
        if actual[name].suffix.lower() in {'.md', '.json', '.txt', '.sh', '.py'}:
            require(not SECRET.search(actual[name].read_bytes()), 'private credential signature: ' + name)
    for role in ['image', 'sdk']:
        asset = data[role]
        require(asset['file'] in actual, 'missing ' + role)
        path = actual[asset['file']]
        require(path.stat().st_size == asset['bytes'] and checksums[asset['file']] == asset['sha256'], role + ' content mismatch')
    for field in ['instructions', 'image_verification', 'hardware_verification']:
        require(data[field] in actual, 'missing ' + field)
    image = load(actual[data['image_verification']])
    require(image.get('sha256') == data['image']['sha256'] and image.get('bytes') == data['image']['bytes'], 'image evidence mismatch')
    require(image.get('source_commit') == data['source_commit'], 'image/source pairing mismatch')
    require(image.get('identity_content_matches') == 0 and image.get('audit_scope'), 'missing clean image audit evidence')
    hardware = load(actual[data['hardware_verification']])
    require(hardware.get('image_sha256') == data['image']['sha256'] and hardware.get('build_source_commit') == data['source_commit'], 'hardware evidence mismatch')
    if data['channel'] == 'stable':
        require(hardware.get('stable_acceptance') is True, 'stable release requires actual acceptance')
    inspect_sdk(actual[data['sdk']['file']], data)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('manifest', type=Path)
    parser.add_argument('--assets', type=Path)
    args = parser.parse_args()
    try:
        data = load(args.manifest)
        metadata(data)
        if args.assets:
            check_assets(args.assets, data)
            print('PASS paired assets, checksums, source association and known private signatures')
            print('Image audit and hardware evidence retain their stated scope; no new hardware test was performed.')
        else:
            print('PASS metadata only; real assets and remote release still require verification')
        return 0
    except (GateError, OSError, ValueError, KeyError, TypeError, tarfile.TarError, ET.ParseError) as exc:
        print('FAIL ' + str(exc), file=sys.stderr)
        return 1


if __name__ == '__main__':
    sys.exit(main())
