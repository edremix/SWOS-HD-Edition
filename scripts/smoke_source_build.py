"""Exercise the real source-built launcher, GPU, input and offline achievement bridge."""
import argparse,ctypes,hashlib,json,os,subprocess
from pathlib import Path
def argv(command):
 count=ctypes.c_int();parse=ctypes.windll.shell32.CommandLineToArgvW;parse.restype=ctypes.POINTER(ctypes.c_wchar_p)
 values=parse('swos.exe '+command,ctypes.byref(count))
 try:return [values[i] for i in range(1,count.value)]
 finally:ctypes.windll.kernel32.LocalFree(values)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--package',type=Path,required=True);p.add_argument('--game',type=Path,required=True);p.add_argument('--work',type=Path,required=True);p.add_argument('--report',type=Path,required=True);a=p.parse_args()
 package=a.package.resolve();work=a.work.resolve()
 if work.exists():raise ValueError('Use a fresh isolated smoke-test directory')
 work.mkdir(parents=True);launcher=package/'SWOS HD Launcher.exe';exe=package/'bin-hd-menu/swos.exe'
 env={k:v for k,v in os.environ.items() if not k.startswith(('RL_','RECOMPLAUNCHER'))}
 env['SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS']='0'
 def run(cmd,timeout=60):
  r=subprocess.run(cmd,cwd=work,env=env,capture_output=True,encoding='utf-8',errors='replace',timeout=timeout)
  if r.returncode:raise RuntimeError('Smoke process failed, code '+str(r.returncode)+': '+r.stderr[-2000:])
  return r.stdout
 run([str(launcher),'--prepare','--game='+str(a.game.resolve()),'--data='+str(work/'data')])
 report={'profile':'clean-original-source-build','renderAndFXAA':[],'controllers':[],'privateGameDataPublished':False}
 def plan(render='720p',fxaa=False,shared=True,keyboard=False):
  data=work/'data';(data/'settings.json').write_text(json.dumps({'display':'1280x720','render':render,'window':'windowed','fxaa':fxaa,'shared_controller':shared,'keyboard':keyboard}))
  j=json.loads(run([str(launcher),'--print-launch','--data='+str(data)]));return argv(j['arguments'])
 def native(args,folder,extra):
  folder.mkdir(parents=True,exist_ok=True);log=folder/'native.log'
  replace={'--user_data_root':str(folder),'--cache_root':str(folder/'cache'),'--log_file':str(log)}
  args=[x for x in args if x.split('=',1)[0] not in replace]+[k+'='+v for k,v in replace.items()]+extra
  run([str(exe),*args]);return log.read_text(encoding='utf-8',errors='replace')
 for quality,scale in [('720p',1),('1440p',2),('2160p',3)]:
  for fxaa in [False,True]:
   args=plan(quality,fxaa);folder=work/(quality+('-fxaa' if fxaa else '-none'))/'graphics-engine-test'
   log=native(args,folder,['--swos_hd=true','--swos_graphics_test=true'])
   if 'actual renderer scale: '+str(scale)+'x'+str(scale) not in log:raise RuntimeError('Actual GPU scale mismatch')
   post='fxaa' if fxaa else 'none'
   if 'source-build smoke options: scale='+str(scale)+' post='+post not in log:raise RuntimeError('Native render/post-effect option mismatch')
   checks=json.loads((folder/'graphics-palette.json').read_text())
   # 26 checks apply without the legacy HD data mod; its 128 extra mod checks
   # are intentionally not represented as tested by this clean original profile.
   if checks['failed'] or checks['passed']!=26:raise RuntimeError('Graphics regression')
   report['renderAndFXAA'].append({'render':quality,'actualScale':scale,'fxaa':fxaa,'graphicsChecks':checks['passed']})
   print(quality+' '+post+': passed',flush=True)
 for shared in [True,False]:
  folder=work/('shared' if shared else 'separate')/'controller-engine-test';native(plan(shared=shared),folder,['--swos_input_test=true']);j=json.loads((folder/'controller-routing.json').read_text())
  if j['passed']!=7 or j['shared']!=shared:raise RuntimeError('Controller regression')
  report['controllers'].append({'shared':shared,'checks':7})
 env['RL_ACH_TEST']='1';folder=work/'achievement-engine-test';native(plan(),folder,['--swos_achievement_test=true']);j=json.loads((folder/'achievement-bridge.json').read_text())
 if j['catalog']!=12 or j['gamerscore']!=200 or not j['nativeCallbackAndDeduplication']:raise RuntimeError('Achievement bridge regression')
 report['achievements']={k:j[k] for k in ['catalog','gamerscore','uniqueIds','saveOpenFiltering','nativeCallbackAndDeduplication','localTestOnly']};report['cloudAwardsTested']=False
 report['binaries']={name:hashlib.sha256((package/'bin-hd-menu'/name).read_bytes()).hexdigest() for name in ['swos.exe','rexruntime.dll','rexgpu-swos-hd.dll']}
 a.report.write_text(json.dumps(report,indent=2)+'\n');print('Native source-build smoke checks passed. No personal achievement profile was used.')
if __name__=='__main__':main()
