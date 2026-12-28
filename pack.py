from pathlib import Path
import struct
paths=sorted(p for p in Path('assets').rglob('*') if p.is_file() and p.suffix in ('.png','.jpg','.tsv','.mcb','.wav','.mp3'))
assert len(paths)==1109+80+94+3+4,len(paths)
with open('win/resources.bin','wb') as f:
 f.write(struct.pack('<4sI',b'MDP1',len(paths)))
 for p in paths:
  n=p.relative_to('assets').as_posix().encode()
  d=p.read_bytes()
  f.write(struct.pack('<II',len(n),len(d)));f.write(n);f.write(d)
print('Resources',len(paths),Path('win/resources.bin').stat().st_size)
notice=Path('core/LICENSE').read_text('utf8')+'\n\nCredits and scope\n'+Path('core/LICENSE-SCOPE.en.md').read_text('utf8')+'\n\n'+Path('core/ASSET-LICENSES.en.md').read_text('utf8')
notice+='\n\nstb_image  -  Sean Barrett et al.\n'+Path('core/Modules/ThirdParty/stb/stb_image.h').read_text('utf8',errors='replace')[-2580:]
notice+='\n\ndr_mp3 - David Reid et al.\n'+Path('win/dr_mp3.h').read_text('utf8')[-2320:]
for n in ('README.txt','Pixel-OFL.txt','Glow-OFL.txt'):
 notice+='\n\n'+(Path('fonts')/n).read_text('utf-8')
Path('win/credits.txt').write_text(notice,encoding='utf-8')
