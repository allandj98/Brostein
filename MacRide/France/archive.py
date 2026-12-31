"""Package just the files read by Brostein's Mac launcher, in a stable order."""
import hashlib
from pathlib import Path
import sys
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

project = Path(sys.argv[1]).resolve(strict=True)
if project.name != 'Brostein-France-049':
    raise ValueError('Unexpected project name')
dest = project.with_suffix('.zip')
files = {}
with ZipFile(dest, 'x') as out:
    for p in sorted(project.rglob('*')):
        if p.is_symlink():
            raise ValueError(p)
        if not p.is_file():
            continue
        rel = p.relative_to(project)
        if rel.as_posix() in ('start.py', 'README.md'):
            continue
        if rel.parts[0] not in ('Content','Config','Source','DrivOslo.uproject','Kartkilder.txt','Frankrike-kartdata.md','france.json'):
            raise ValueError(rel)
        if p.suffix.lower() in ('.key','.exe','.dll','.dylib','.pfx','.pem','.env','.log','.sh'):
            raise ValueError(rel)
        data = p.read_bytes()
        if p.suffix == '.ini' and b'securitytoken' in data.lower():
            raise ValueError(rel)
        entry = ZipInfo(p.relative_to(project.parent).as_posix(), (2026,12,31,0,0,0))
        entry.create_system = 3
        entry.external_attr = (0o100644 << 16)
        out.writestr(entry, data, compress_type=ZIP_DEFLATED, compresslevel=6)
        files[entry.filename] = hashlib.sha256(data).digest()
with ZipFile(dest) as archive:
    if len(files) < 400 or archive.testzip() or {k:hashlib.sha256(archive.read(k)).digest() for k in archive.namelist()} != files:
        raise RuntimeError('Archive validation failed')
print('Verified project files:',len(files), 'bytes:',dest.stat().st_size)
