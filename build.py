from pathlib import Path
import subprocess as sp,sys,re,os,time,concurrent.futures as cf,shutil
root=Path(__file__).resolve().parent
os.chdir(root); (root/'tmp').mkdir(exist_ok=True)
os.environ.update(TMP=str(root/'tmp'),TEMP=str(root/'tmp'))
cc='llvm/bin/clang++.exe'
common=[cc,'-std=c++20','-Isrc/Sources','-Isrc/Tests','-Icore/Modules/ThirdParty/stb','-Iwin','-DUNICODE','-D_UNICODE','-DWIN32_LEAN_AND_MEAN','-DNOMINMAX','-D_WIN32_WINNT=0x0A00','-ffp-contract=off','-fno-fast-math','-ffunction-sections','-fdata-sections','-O2','-fno-omit-frame-pointer','-Wno-missing-field-initializers']
ld=[cc,'-static','-s','-Wl,--gc-sections','-Wl,--stack,8388608']
def run(cmd):
 r=sp.run([str(a) for a in cmd],stdout=sp.PIPE,stderr=sp.STDOUT)
 if r.returncode or r.stdout: print(r.stdout.decode('utf8','replace')[:2400],flush=True)
 if r.returncode: raise RuntimeError(str(cmd[0])+" failed "+str(r.returncode))
obj=Path('obj');obj.mkdir(exist_ok=True)
srclist=re.findall(r'(Sources/[^\s]+\.cpp)',Path('src/Modules/core-sources.cmake').read_text())
headerTime=max(h.stat().st_mtime for h in Path('src/Sources').rglob('*.hpp'))
def compile_obj(n):
 p=Path('src')/n
 o=obj/(p.stem+'.o')
 if not o.exists() or o.stat().st_mtime<max(headerTime,p.stat().st_mtime):
  run(common+['-c',p,'-o',o])
 return o
lib=obj/'libMD.a'
if 'core' in sys.argv or not lib.exists():
 with cf.ThreadPoolExecutor(8) as p:obs=list(p.map(compile_obj,srclist))
 run(['llvm/bin/llvm-ar.exe','rcs',lib,*obs]);print('core compiled',len(obs),lib.stat().st_size)
if 'tests' in sys.argv:
 def one(name):
  exe=obj/(name+'.exe')
  run(common+['src/Tests/'+name+'.cpp',lib,*ld[1:],'-o',exe])
 with cf.ThreadPoolExecutor(5) as p:list(p.map(one,sys.argv[sys.argv.index('tests')+1:]))
if 'host' in sys.argv:
 res=obj/'data.res'
 if not res.exists() or 'pack' in sys.argv:
  run([sys.executable,'pack.py'])
  run(['llvm/bin/llvm-rc.exe','/C','65001','/FO',res,'win/game.rc'])
 extra=['-DMD_REGRESSION'] if 'qa' in sys.argv else []
 for nm in ['codecs','main']:
  fp=Path('win/'+nm+'.cpp'); o=obj/(nm+'.o')
  if nm=='main' or 'pack' in sys.argv or not o.exists() or o.stat().st_mtime<fp.stat().st_mtime:
   run(([cc,'-O2','-std=c++20','-Icore/Modules/ThirdParty/stb'] if nm=='codecs' else common+extra)+['-c',fp,'-o',o])
 exe='QA.exe' if extra else 'MachDefense.exe'
 run(ld+['-municode','-mwindows','obj/main.o','obj/codecs.o',lib,res,'-ld3d11','-ld3dcompiler_47','-ldxgi','-lxaudio2_9','-lole32','-lshell32','-lwinmm','-lcomctl32','-lgdi32','-luser32','-o',exe]);print(exe,Path(exe).stat().st_size)



