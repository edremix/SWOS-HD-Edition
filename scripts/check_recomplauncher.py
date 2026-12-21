"""Check schema and optionally exercise a portable release with your own package.

Requires jsonschema. Never commit the test folder (it contains imported game data).
"""
import argparse, hashlib, json, os, subprocess, zipfile
from pathlib import Path
import jsonschema

def check(schema, archive=None, rom=None, work=None):
    root = Path(__file__).resolve().parents[1]
    profile = json.loads((root/'recomplauncher.json').read_text())
    jsonschema.validate(profile, json.loads(schema.read_text(encoding='utf-8-sig')))
    results = {'schema': 'passed'}
    if archive is None:
        return results
    assert work and not work.exists(), 'Choose a new test folder'
    work.mkdir(parents=True)
    with zipfile.ZipFile(archive) as z:
        assert json.loads(z.read('recomplauncher.json')) == profile
        assert not any(n.startswith('recompdata/') or n.lower().endswith(('.xex', '.xzp', '.xwb', '.xsb', '.live')) for n in z.namelist())
        z.extractall(work)
    data = work/'recompdata'
    exe = work/'SWOS HD Launcher.exe'
    env = dict(os.environ, RECOMPLAUNCHER='1', RECOMPLAUNCHER_DATA=str(data), RECOMPLAUNCHER_MODE='desktop')
    def run(*args, expected=0, extra_env=None):
        p = subprocess.run([str(exe), *args], cwd=work.parent, env={**env, **(extra_env or {})}, capture_output=True, encoding='utf-8', timeout=120)
        assert p.returncode == expected, (p.returncode, p.stdout, p.stderr)
        return p.stdout if expected==0 else p.stdout+p.stderr
    plan = json.loads(run('--print-launch'))
    assert plan['workingDirectory'] == str(data)
    assert '--fullscreen=false' in plan['arguments']
    assert str(data/'saves') in plan['arguments'] and str(data/'cache') in plan['arguments']
    assert '--fullscreen=true' in json.loads(run('--print-launch', extra_env={'RECOMPLAUNCHER_MODE':'bigpicture'}))['arguments']
    chosen = 0
    for setting in profile['settings']:
        for choice in setting['choices']:
            settings = {**profile['config'][0]['new'], **choice['set']}
            (data/'settings.json').write_text(json.dumps(settings))
            args = json.loads(run('--print-launch'))['arguments']
            for key, value in choice['set'].items():
                if key=='display':
                    w,h=value.split('x'); assert f'--window_width={w}' in args and f'--window_height={h}' in args
                elif key=='window': assert ('--fullscreen=true' in args) == (value=='fullscreen')
                elif key=='fxaa': assert ('--swap_post_effect=fxaa' in args) == (value=='true')
                elif key=='keyboard': assert f'--mnk_mode={value}' in args
                elif key=='shared_controller': assert f'--swos_shared_controller={value}' in args
                elif key=='render':
                    scale={'720p':1,'1440p':2,'2160p':3}[value]
                    for flag in ['resolution_scale','draw_resolution_scale_x','draw_resolution_scale_y']:
                        assert f'--{flag}={scale}' in args
            chosen += 1
    (data/'settings.json').unlink()
    results['settingsChoices'] = chosen
    combinations=0
    displays=next(s['choices'] for s in profile['settings'] if s['id']=='display')
    for display in displays:
        for quality,scale in [('720p',1),('1440p',2),('2160p',3)]:
            settings={**profile['config'][0]['new'],**display['set'],'render':quality}
            (data/'settings.json').write_text(json.dumps(settings))
            args=json.loads(run('--print-launch'))['arguments']
            w,h=settings['display'].split('x')
            assert f'--window_width={w}' in args and f'--window_height={h}' in args
            for flag in ['resolution_scale','draw_resolution_scale_x','draw_resolution_scale_y']:
                assert f'--{flag}={scale}' in args
            assert '--swos_hd=true' in args and '--async_shader_compilation=false' in args
            combinations+=1
    (data/'settings.json').write_text(json.dumps({'render':'invalid'}))
    assert 'Unknown internal rendering preset' in run('--print-launch',expected=2)
    (data/'settings.json').unlink()
    results['independentDisplayRenderCombinations']=combinations
    bad = work/'not-a-game.bin'; bad.write_bytes(b'Not SWOS')
    assert 'wrong-input game ' in run('--prepare', '--game='+str(bad), expected=2)
    assert not (data/'build/prepared.json').exists()
    if rom:
        text=run('--prepare','--game='+str(rom))
        assert 'progress 1 HD content ready' in text
        with zipfile.ZipFile(work/'content.zip') as z: manifest=json.loads(z.read('manifest.json'))
        for row in manifest['files']: assert hashlib.sha256((work/row['path']).read_bytes()).hexdigest()==row['sha256']
        assert 'progress 1 Already built' in run('--prepare')
        # Refuse a wrong explicit copy even when the previous build was complete.
        assert 'wrong-input game ' in run('--prepare','--game='+str(bad),expected=2)
        sample=work/manifest['files'][0]['path']; sample.unlink()
        leftover=data/'build/prepare-stage'; leftover.mkdir(); (leftover/'cancelled.tmp').write_bytes(b'interrupted')
        assert 'progress 1 HD content ready' in run('--prepare')
        assert not leftover.exists() and sample.exists()
        # Bumping the content generation must rebuild without asking for the player's copy.
        with zipfile.ZipFile(work/'content.zip') as z: entries={n:z.read(n) for n in z.namelist()}
        manifest['version']+='-next';entries['manifest.json']=json.dumps(manifest).encode()
        with zipfile.ZipFile(work/'content.zip','w',zipfile.ZIP_DEFLATED) as z:
            for n,b in entries.items(): z.writestr(n,b)
        assert 'progress 1 HD content ready' in run('--prepare')
        results.update(importedFileHashes=len(manifest['files']), invalidCopyRejected=True, repeatSetup=True, interruptedSetupRecovery=True, rebuildWithoutCopy=True)
        # Test the actual shipped runtime with exactly the resolved paths and HD flags.
        graphics={}
        for quality,scale in [('720p',1),('1440p',2),('2160p',3)]:
            probe=data/'cache'/quality/'graphics-engine-test'
            probe.parent.mkdir(parents=True,exist_ok=True)
            log=probe.parent/'render.log'
            command=plan['arguments'].replace('--swos_graphics_test=false','--swos_graphics_test=true').replace(str(data/'saves'),str(probe)).replace(str(data/'logs/swos.log'),str(log))
            for flag in ['resolution_scale','draw_resolution_scale_x','draw_resolution_scale_y']:
                command=command.replace(f'--{flag}=1',f'--{flag}={scale}')
            p=subprocess.run('"'+plan['program']+'" '+command,cwd=data,env=env,timeout=120,capture_output=True)
            assert p.returncode==0,(p.returncode,p.stderr[-1000:])
            qa=json.loads((probe/'graphics-palette.json').read_text());assert qa['failed']==0
            assert f'actual renderer scale: {scale}x{scale}' in log.read_text(encoding='utf-8'),quality
            graphics[quality]=qa['passed']
        results['graphicsRuntimeChecksPerRenderPreset']=graphics
        probe=data/'cache/save-backend-roundtrip'
        for phase in ['create','read']:
            command=plan['arguments'].replace(str(data/'saves'),str(probe))+' --swos_save_backend_test='+phase
            p=subprocess.run('"'+plan['program']+'" '+command,cwd=data,env=env,timeout=120,capture_output=True)
            assert p.returncode==0
            assert json.loads((probe/(phase+'.json')).read_text())['contentAndVfsPassed']
        results['saveBackendRoundtrip']='passed'
        for shared in ['true','false']:
            probe=data/('cache/'+shared+'/controller-engine-test')
            command=plan['arguments'].replace(str(data/'saves'),str(probe)).replace('--swos_shared_controller=true','--swos_shared_controller='+shared)+' --swos_input_test=true'
            p=subprocess.run('"'+plan['program']+'" '+command,cwd=data,env=env,timeout=120,capture_output=True)
            assert p.returncode==0
            assert json.loads((probe/'controller-routing.json').read_text())['passed']==7
        results['controllerRoutingChecksPerMode']=7
    results['archive']='passed'
    return results

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--schema',type=Path,required=True)
    p.add_argument('--archive',type=Path)
    p.add_argument('--rom',type=Path)
    p.add_argument('--work',type=Path)
    p.add_argument('--report',type=Path)
    a=p.parse_args();result=check(a.schema,a.archive,a.rom,a.work)
    if a.report:a.report.write_text(json.dumps(result,indent=2))
    print(json.dumps(result,indent=2))
