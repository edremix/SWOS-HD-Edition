"""Verify source pins and exact historical graphics patch before configuring CMake."""
import argparse,hashlib,json,subprocess
from pathlib import Path
REPO=Path(__file__).resolve().parents[1]
def git(p,*a):return subprocess.check_output(['git','-C',str(p),*a],stderr=subprocess.STDOUT).decode().strip()
def verify_children(parent):
 for line in git(parent,'ls-tree','-r','HEAD').splitlines():
  meta,path=line.split('\t',1);mode,kind,revision=meta.split()
  if mode!='160000':continue
  folder=parent/path
  if not (folder/'.git').exists():continue
  if git(folder,'rev-parse','HEAD')!=revision:raise SystemExit('Wrong nested dependency '+path)
  if git(folder,'diff','--name-only','HEAD'):raise SystemExit('Modified dependency '+path)
  verify_children(folder)
def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,required=True);a=p.parse_args();lock=json.loads((REPO/'native/dependencies.lock.json').read_text())
 for name,key in [('rexglue','rexglue'),('achievements','achievements')]:
  if git(a.root/name,'rev-parse','HEAD')!=lock[key]['revision']:raise SystemExit('Wrong '+name+' revision')
 sdk=a.root/'rexglue'
 verify_children(sdk)
 verify_children(a.root/'achievements')
 if git(a.root/'achievements','diff','--name-only','HEAD'):raise SystemExit('Modified achievement SDK')
 for row in lock['rexglue']['submodules']:
  folder=sdk/row['path']
  if (folder/'.git').exists() and git(folder,'rev-parse','HEAD')!=row['revision']:raise SystemExit('Wrong submodule '+row['path'])
 # Reverse-check ensures every hunk in the published patch is present. Diff
 # comparison also refuses additional unpublished SDK source modifications.
 patch=(REPO/'native/patches/swos-gpu-0.10.1.patch').read_text()
 paths=[line[6:] for line in patch.splitlines() if line.startswith('+++ b/')]
 actual=git(sdk,'diff','--name-only','HEAD')
 if sorted(actual.splitlines())!=sorted(paths):raise SystemExit('Unexpected SDK edits: '+actual)
 for name,digest in lock['gpuPatch']['patchedFileSha256'].items():
  if hashlib.sha256((sdk/name).read_text().encode('utf-8')).hexdigest()!=digest:raise SystemExit('Unpublished SDK edit in '+name)
 subprocess.run(['git','-C',str(sdk),'apply','--reverse','--check',str(REPO/'native/patches/swos-gpu-0.10.1.patch')],check=True)
 print('Dependency revisions and historical GPU patch verified.')
if __name__=='__main__':main()
