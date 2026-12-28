"""Build a clean original-data profile from native source-build outputs.

No opaque HD payload is an input. Game assets/audio, roster databases and logos
are NOT written to the public ZIP: content.zip contains copy/hash instructions.
Generated guest C++ and personal data are never added to this archive.
"""
import argparse,hashlib,json,os,shutil,subprocess,zipfile
from pathlib import Path
from prepare_original import extract,ROM_SHA256
ROOT=Path(__file__).resolve().parents[1]
def build(game,native,output,csc):
 if output.exists():raise ValueError('Use a new empty output path')
 originals=extract(game);output.mkdir(parents=True)
 rows=[]
 for name,data in sorted(originals.items()):
  digest=hashlib.sha256(data).hexdigest();rows.append({'path':'mods/2026-27-menu/game/'+name,'mode':'copy','source':name,'sha256':digest,'sourceSha256':digest})
 with zipfile.ZipFile(output/'content.zip','w',zipfile.ZIP_DEFLATED) as z:
  z.writestr('manifest.json',json.dumps({'title':'SWOS public source build','version':'original-source-v1','romSha256':ROM_SHA256,'files':rows},sort_keys=True))
 (output/'bin-hd-menu').mkdir()
 for name in ['swos.exe','rexruntime.dll','rexgpu-swos-hd.dll']:shutil.copy2(native/name,output/'bin-hd-menu'/name)
 (output/'source-profile.json').write_text(json.dumps({'profile':'original-source-build','assets':'Reconstructed locally from the player copy; no third-party HD data included.'})+'\n')
 subprocess.run([str(csc),'/nologo','/target:winexe','/platform:x64','/optimize+','/main:Launcher','/out:'+str(output/'SWOS HD Launcher.exe'),'/win32icon:'+str(ROOT/'assets/icons/swos-original-style-v2.ico'),'/resource:'+str(ROOT/'assets/icons/swos-original-style-v2.png')+',swos-brand.png',*[('/reference:'+n+'.dll') for n in ['System.Windows.Forms','System.Drawing','System.IO.Compression','System.IO.Compression.FileSystem','System.Web.Extensions','Microsoft.CSharp']],*[str(ROOT/'source'/n) for n in ['Launcher.cs','LauncherWindow.cs','LauncherIntegration.cs','PortableContent.cs','Installer.cs']]],check=True)
 shutil.copy2(ROOT/'recomplauncher.json',output/'recomplauncher.json')
 docs=output/'docs';docs.mkdir()
 licenses=output/'licenses';licenses.mkdir()
 for file in (ROOT/'licenses').glob('*'):
  if file.is_file():shutil.copy2(file,licenses/file.name)
 shutil.copy2(ROOT/'native/REXGLUE-LICENSE',licenses/'ReXGlue-LICENSE')
 for name in ['NATIVE-BUILD.md','NATIVE-PROVENANCE.json']:shutil.copy2(ROOT/'docs'/name,docs/name)
 (docs/'SETUP.html').write_text('<!doctype html><meta charset="utf-8"><title>SWOS source-build setup</title><p>Choose your display, rendering and controller settings, then Play. Supply your original World Xbox 360 LIVE package when asked. This clean source-build profile uses original game data and includes no HD roster or logo data. See NATIVE-BUILD.md.</p>')
 (output/'README.txt').write_text('SWOS clean original-data source build. Unzip to a short writable path. Start SWOS HD Launcher.exe; supply your original World Xbox 360 LIVE package. Separate saves; no automatic migration. This does not reproduce the unreviewed HD asset/roster payload of legacy releases.\n')
 archive=output.with_suffix('.zip')
 with zipfile.ZipFile(archive,'w',zipfile.ZIP_DEFLATED,compresslevel=6) as z:
  for file in sorted(output.rglob('*')):
   if file.is_file():z.write(file,file.relative_to(output).as_posix())
 archive.with_suffix('.zip.sha256').write_text(hashlib.sha256(archive.read_bytes()).hexdigest()+'  '+archive.name+'\n')
 print(str(archive))
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game',type=Path,required=True);p.add_argument('--native-bin',type=Path,required=True);p.add_argument('--output',type=Path,required=True);p.add_argument('--csc',type=Path,default=Path(os.environ.get('WINDIR','C:/Windows'))/'Microsoft.NET/Framework64/v4.0.30319/csc.exe');a=p.parse_args();build(a.game,a.native_bin,a.output,a.csc)
