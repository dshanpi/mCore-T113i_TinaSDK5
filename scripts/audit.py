from pathlib import Path
import sys,os,re,hashlib,json,subprocess
root=Path(sys.argv[1]).resolve()
def need(ok,msg):
    if not ok:raise RuntimeError(str(msg))
bad=re.compile(r'carplay|m238-|t113-|t113-mfi|t113-pair|hostapd|dhcpcd|dnsmasq|udhcpc|adbd|\.ssh/|\.ash_history|\.key$|\.pem$|\.p12$|/link\.json|mesh\.conf|wpa\.conf|/p2p-peer|discovery\.enabled|\.crt$|authorized_keys|\.pfx$|\.der$|var/lib/bluetooth/',re.I)
sign=re.compile(rb'-----BEGIN (?:RSA |EC |OPENSSH |ENCRYPTED )?PRIVATE KEY-----\s+[A-Za-z0-9+/=]{32,}|github_pat_[A-Za-z0-9_]{30,}|gh[pousr]_[a-zA-Z0-9]{30,}|Authorization\s*:\s*Bearer\s+[A-Za-z0-9_.-]{32,}')
for d in [root,root/'run',root/'etc',root/'etc/dskvm-raw-lab']:
    need(d.stat().st_uid==0 and not (d.stat().st_mode&0o022),d)
need(root.joinpath('tmp').stat().st_mode&0o1777==0o1777,'sticky tmp')
need(sys.argv[2] in (root/'etc/dskvm-release').read_text(),'build revision')
need(all(x.split(':')[1].strip('!*x')=='' for x in (root/'etc/shadow').read_text().splitlines()),'account credentials')
need((root/'etc/dskvm-raw-lab').stat().st_mode & 0o777==0o700,'pair directory')
checks={}
for f in sorted(root.rglob('*')):
    rel=f.relative_to(root).as_posix()
    need(not bad.search(rel),rel)
    if f.is_symlink():
        need(not os.readlink(f).startswith('/home/'),rel)
    elif f.is_file():
        b=f.read_bytes()
        need(not sign.search(b),rel)
        checks[rel]=hashlib.sha256(b).hexdigest()
need(not list((root/'etc/dskvm-raw-lab').iterdir()),'pairing state')
need(not list((root/'root').iterdir()),'home state')
need((root/'etc/network/interfaces').read_text().splitlines()[-1]=='iface lo inet loopback','network config')
need(set(x.name for x in (root/'etc/init.d').glob('S*'))==set(
    'S01syslogd S02klogd S20urandom S25cedar_dev S30dbus S35aic8800 S40network S47testplus-audio S90dskvm'.split()),'startup list')
for d in ['usr/bin/kvm-display','usr/lib/kvm-display/group.sh','usr/lib/kvm-display/run.sh','usr/lib/kvm-display/signal.sh','usr/lib/kvm-display/install-pair.sh','etc/init.d/S90dskvm','etc/init.d/S35aic8800']:
    subprocess.run(['sh','-n',str(root/d)],check=True)
apps={}
for n in 'usr/lib/kvm-display/d81 usr/lib/kvm-display/direct usr/lib/kvm-display/rf80 usr/lib/kvm-display/osd80 usr/lib/kvm-display/dsmedia usr/lib/kvm-display/deprobe usr/lib/kvm-display/checkstrip usr/bin/dspanel usr/sbin/wpa_supplicant usr/sbin/wpa_cli usr/sbin/iw sbin/ip'.split():
    f=root/n
    b=f.read_bytes()
    need(os.access(f,os.X_OK) and b[:6]==b'\x7fELF\x01\x01' and b[18:20]==b'\x28\x00',n)
    apps[n]=checks[n]
    for lib in re.findall(r'Shared library: \[(.*?)\]',subprocess.check_output(['readelf','-d',str(f)],text=True,env=dict(os.environ,LC_ALL='C'))):
        need(any((root/p/lib).is_file() for p in ['lib','usr/lib']),lib)
for k in ['PACKET','UNIX','CFG80211','IPV6']:
    need('CONFIG_'+k+'=y\n' in Path('inputs/kernel.config').read_text(),k)
need(b'vermagic=5.4.61 ' in (root/'lib/modules/5.4.61/aic8800_fdrv.ko').read_bytes(),'module version')
print(json.dumps(dict(source_commit=sys.argv[2],identity_content_matches=0,
    audit_scope='Staged rootfs paths, startup allowlist, empty provisioning/home, selected credential signatures, shell syntax, ARM32 ELF and direct libraries. Packed UBIFS compared byte-for-byte by pack.py. Not a device test.',
    regular_files=len(checks),arm32=apps,radio=(root/'usr/share/dskvm/radio.sha256').read_text().splitlines()),indent=2))
