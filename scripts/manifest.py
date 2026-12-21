from pathlib import Path
import hashlib
root=Path(__file__).resolve().parents[1]
def write(path,base,files):
    lines=[]
    for p in sorted(files):
        rel=p.relative_to(base).as_posix()
        if any(part.startswith('rebuild.') for part in p.parts) or p.is_symlink() or not p.is_file() or '__pycache__' in p.parts or rel=='device/config/chips/t113_i/configs/dshanpi_mcorew/board.dts':
            continue
        lines.append(hashlib.sha256(p.read_bytes()).hexdigest()+'  '+rel+'\n')
    (root/path).write_bytes(''.join(lines).encode())
write('meta/overlay.sha256',root/'overlay',(root/'overlay').rglob('*'))
write('meta/receiver.sha256',root,[p for d in ['scripts','tests','apps','app'] for p in (root/d).rglob('*')])
