from pathlib import Path, PurePosixPath
from zipfile import ZipFile
from hashlib import sha256,sha1
import sys, re, subprocess, collections
ipafile=Path(sys.argv[1])
s=sha256(ipafile.read_bytes()).hexdigest()
if s!='882fe8efa9a0c3d51c23da190ee3d30376a1b6766e16cc6b87daf09b98dc92b1':raise SystemExit('Use the supplied WeMade HM:Defense 1.0.3 file. The content hash does not match.')
import json,shutil
expected=json.loads(Path('match.json').read_text(encoding='utf-8'))
shutil.copytree('src/Resources','assets',dirs_exist_ok=True)
cnt=collections.Counter()
missing=[]
root=Path('assets')
with ZipFile(ipafile) as z:
 for item in z.infolist():
    r=PurePosixPath(item.filename)
    if str(r.parent)!='Payload/MachDefense.app': continue
    ext=r.suffix.lower()
    typename={'.png':'Images','.jpg':'Images','.wav':'Audio','.mp3':'Audio','.mcb':'RawData','.tbl':'RawData','.tble':'RawData'}.get(ext)
    if not typename:continue
    assert re.fullmatch(r'[ a-zA-Z0-9.+_~@()-]+',r.name),r.name
    data=z.read(item)
    gh=sha1(('blob %d\0'%len(data)).encode()+data).hexdigest()
    target='Resources/'+ ('OriginalImages' if typename=='Images' else typename)+'/'+r.name
    yes=expected.get(target)==gh
    cnt[(ext,yes)]+=1
    if not yes:missing.append(str(r.name))
    if ext not in ('.tbl','.tble'):
        p=root/typename/r.name;p.parent.mkdir(exist_ok=True,parents=True);p.write_bytes(data)
print('Compared against prepared project file identifiers:',cnt,'mismatches:',missing[:12])
if missing:raise SystemExit('Package mismatch')
