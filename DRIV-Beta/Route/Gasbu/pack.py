"""Install a validated Gåsbu build into this worktree, including archive hashes."""
from pathlib import Path
import hashlib,gzip,re,sys,shutil
import validate
root=Path(__file__).resolve().parents[3]
directory=Path(sys.argv[1])
validate.check(directory)
expander=root/'DRIV-UE-Kilde/Expand-HamarSpania.ps1'
sources=root/'DRIV-Beta/Route/HamarSpania'
data=root/'DRIV-Beta/Content/DrivData'
source=expander.read_bytes()
for name in ('hamar-gasbu','gasbu-arena'):
    raw=(directory/(name+'.bin')).read_bytes()
    h=hashlib.sha256(raw).hexdigest().upper()
    dest=sources/(name+'.bin.gz')
    dest.write_bytes(gzip.compress(raw,compresslevel=6,mtime=0))
    assert gzip.decompress(dest.read_bytes())==raw
    key=b"    '"+name.encode()+b"'"
    if key not in source:
        source=source.replace(b"    'hamar-tangen'",key+b"       = '"+b'0'*64+b"'"+(b'\r\n' if b'\r\n' in source else b'\n')+b"    'hamar-tangen'")
    source,n=re.subn(b"("+key+b" *= ')[A-F0-9]{64}",lambda a:a[1]+h.encode(),source)
    assert n==1
    print(name,len(raw),h,flush=True)
expander.write_bytes(source)
shutil.copyfile(directory/'hamar-gasbu.csv',data/'hamar-gasbu.csv')
