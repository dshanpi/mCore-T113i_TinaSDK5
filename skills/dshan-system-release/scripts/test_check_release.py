"""Behavior checks for the paired-release gate; all content is synthetic."""
import copy
import hashlib
import io
import json
from pathlib import Path
import tarfile
import tempfile
import unittest

import check_release as gate


def digest(data):
    return hashlib.sha256(data).hexdigest()


class ReleaseGateTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.root = Path(self.temp.name)
        self.component = b'<manifest><project name="fixture" revision="' + b'a' * 40 + b'"/></manifest>'
        self.source = b'synthetic overlay data\n'
        self.base = {'name':'Fixture SDK', 'version':'fixture-v1', 'acquisition':'test fixture', 'manifest':'meta/source-manifest.xml', 'manifest_sha256':digest(self.component)}
        self.data = {'schema_version':1, 'repository':'fixture/repo', 'tag':'fixture-v1', 'channel':'prerelease', 'hardware':'fixture board', 'source_commit':'b' * 40, 'docs_url':'https://example.invalid/', 'private_assets_included':False, 'known_limitations':['test fixture'], 'base_sdk':self.base, 'instructions':'README.md', 'image_verification':'image.json', 'hardware_verification':'hardware.json', 'image':{'file':'fixture.img', 'sha256':digest(b'image fixture'), 'bytes':13}}
        self.pair = {'schema_version':1, 'release_tag':self.data['tag'], 'source_commit':self.data['source_commit'], 'image_sha256':self.data['image']['sha256'], 'base_sdk':self.base, 'build_instructions':'GETTING_STARTED.md'}

    def sdk(self, extra=None, pair=None, include_code=True):
        files = {'SDK-PAIRING.json':json.dumps(pair or self.pair).encode(), 'meta/source-manifest.xml':self.component}
        if include_code:
            files.update({'GETTING_STARTED.md':b'fixture instructions', 'scripts/apply_overlay.sh':b'#!/bin/sh\nexit 0\n', 'overlay/fixture.c':self.source, 'meta/overlay.sha256':(digest(self.source) + '  ./fixture.c\n').encode()})
        files.update(extra or {})
        path = self.root / 'sdk.tar.gz'
        with tarfile.open(path, 'w:gz') as archive:
            for name, content in files.items():
                member = tarfile.TarInfo(name)
                member.size = len(content)
                archive.addfile(member, io.BytesIO(content))
        return path

    def package(self):
        sdk = self.sdk()
        self.data['sdk'] = {'file':sdk.name, 'sha256':gate.sha(sdk), 'bytes':sdk.stat().st_size}
        (self.root / 'fixture.img').write_bytes(b'image fixture')
        (self.root / 'README.md').write_text('Synthetic instructions', encoding='utf-8')
        for name, data in {'release.json':self.data, 'image.json':{'sha256':self.data['image']['sha256'], 'bytes':13, 'source_commit':'b' * 40, 'identity_content_matches':0, 'audit_scope':'synthetic fixture'}, 'hardware.json':{'image_sha256':self.data['image']['sha256'], 'build_source_commit':'b' * 40}}.items():
            (self.root / name).write_text(json.dumps(data), encoding='utf-8')
        (self.root / 'SHA256SUMS').write_text(''.join(gate.sha(path) + '  ' + path.name + '\n' for path in sorted(self.root.iterdir()) if path.name != 'SHA256SUMS'), encoding='utf-8')

    def test_complete_pair_passes(self):
        self.package()
        gate.metadata(self.data)
        gate.check_assets(self.root, self.data)

    def test_changed_image_rejected(self):
        self.package()
        (self.root / 'fixture.img').write_bytes(b'changed image')
        with self.assertRaises(gate.GateError):
            gate.check_assets(self.root, self.data)

    def test_wrong_source_pair_rejected(self):
        pair = copy.deepcopy(self.pair)
        pair['source_commit'] = 'c' * 40
        with self.assertRaises(gate.GateError):
            gate.inspect_sdk(self.sdk(pair=pair), self.data)

    def test_metadata_only_sdk_rejected(self):
        with self.assertRaises(gate.GateError):
            gate.inspect_sdk(self.sdk(include_code=False), self.data)

    def test_missing_declared_source_rejected(self):
        with self.assertRaises(gate.GateError):
            gate.inspect_sdk(self.sdk(extra={'meta/overlay.sha256':(digest(self.source)+'  ./missing.c\n').encode()}), self.data)

    def test_private_signatures_rejected(self):
        fixtures = [b'github_' + b'pat_' + b'X'*50, b'-----BEGIN PRIVATE KEY-----\n' + b'X'*64 + b'\n-----END PRIVATE KEY-----']
        for fixture in fixtures:
            with self.subTest(kind=fixtures.index(fixture)), self.assertRaises(gate.GateError):
                gate.inspect_sdk(self.sdk(extra={'fixture.txt':fixture}), self.data)

    def test_traversal_rejected(self):
        with self.assertRaises(gate.GateError):
            gate.inspect_sdk(self.sdk(extra={'../outside.txt':b'fixture'}), self.data)


if __name__ == '__main__':
    unittest.main()
