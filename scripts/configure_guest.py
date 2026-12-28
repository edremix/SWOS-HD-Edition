"""Generate private guest sources from a player's extracted supported game."""
import argparse,hashlib,json,subprocess,os
from pathlib import Path
REPO=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--game-root',type=Path,required=True);p.add_argument('--build',type=Path,required=True);p.add_argument('--codegen',type=Path,required=True);a=p.parse_args()
 game=a.game_root.resolve();build=a.build.resolve();build.mkdir(parents=True,exist_ok=True)
 # File hash comes from the verified original STFS extraction, not an HD-patched image.
 expected=json.loads((REPO/'native/original-files.json').read_text())['default.xex']
 if hashlib.sha256((game/'default.xex').read_bytes()).hexdigest()!=expected:raise SystemExit('Unsupported default.xex; extract your original World package first.')
 text=(REPO/'native/swos_manifest.toml').read_text().replace('game_root = "../private/game"','game_root = '+json.dumps(game.as_posix())).replace('file_path = "../private/game/default.xex"','file_path = '+json.dumps((game/'default.xex').as_posix()))
 manifest=build/'swos_manifest.toml'
 changed=not manifest.exists() or manifest.read_text()!=text
 if changed:manifest.write_text(text,encoding='utf-8')
 if changed or not (build/'generated/default/sources.cmake').exists():
  env=dict(os.environ);env['PATH']=str(build/'bin-hd-menu')+os.pathsep+env.get('PATH','')
  subprocess.run([str(a.codegen.resolve()),'codegen',str(manifest)],cwd=build,env=env,check=True)
 print('Guest sources are local build outputs only: '+str(build/'generated/default'))
if __name__=='__main__':main()
