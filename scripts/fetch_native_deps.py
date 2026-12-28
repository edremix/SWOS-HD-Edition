"""Fetch pinned public tool/library sources. Never downloads game data or keys."""
import argparse, concurrent.futures, configparser, json, subprocess
from pathlib import Path
REPO=Path(__file__).resolve().parents[1]
LOCK=json.loads((REPO/'native/dependencies.lock.json').read_text())
WINDOWS={'cli11','libmspack','FFmpeg','tomlplusplus','simde','xxHash','spdlog','fmt','utfcpp','imgui','sdl3','o1heap','inja','tracy'}
def git(folder,*args):
    return subprocess.check_output(['git','-c','credential.helper=','-C',str(folder),*args],stderr=subprocess.STDOUT).decode('utf-8',errors='replace').strip()
def checkout(folder,url,revision):
    if not (folder/'.git').exists():
        folder.mkdir(parents=True,exist_ok=True);git(folder,'init');git(folder,'remote','add','origin',url)
    try: git(folder,'cat-file','-e',revision+'^{commit}')
    except subprocess.CalledProcessError: git(folder,'fetch','--depth=1','origin',revision)
    try: current=git(folder,'rev-parse','HEAD')
    except subprocess.CalledProcessError: current=''
    # Refuse to discard local source edits. An uninitialized HEAD is normal.
    if current!=revision:
        if current and git(folder,'status','--porcelain'):raise RuntimeError('Dirty dependency: '+str(folder))
        git(folder,'checkout','--detach',revision)
    print(folder.name+' '+revision,flush=True)
def nested(folder):
    if not (folder/'.gitmodules').exists():return
    c=configparser.ConfigParser();c.read(folder/'.gitmodules')
    pins={line.split('\t')[1]:line.split()[2] for line in git(folder,'ls-tree','-r','HEAD').splitlines() if line.startswith('160000')}
    for section in c.sections():
        path=c[section]['path'];checkout(folder/path,c[section]['url'],pins[path]);nested(folder/path)
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--root',type=Path,required=True);p.add_argument('--all-platforms',action='store_true');a=p.parse_args()
    root=a.root.resolve();sdk=root/'rexglue';ach=root/'achievements'
    for folder,item in [(sdk,LOCK['rexglue']),(ach,LOCK['achievements'])]:checkout(folder,item['url'],item['revision'])
    git(sdk,'fetch','--depth=1','origin','tag',LOCK['rexglue']['tag'])
    def one(row):checkout(sdk/row['path'],row['url'],row['revision']);nested(sdk/row['path'])
    rows=[row for row in LOCK['rexglue']['submodules'] if a.all_platforms or Path(row['path']).name in WINDOWS]
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:list(pool.map(one,rows))
    nested(ach)
    patch=REPO/'native/patches/swos-gpu-0.10.1.patch'
    try:git(sdk,'apply','--reverse','--check',str(patch))
    except subprocess.CalledProcessError:
        git(sdk,'apply','--check',str(patch));git(sdk,'apply',str(patch))
    print('Pinned sources ready; historical SWOS GPU patch applied. No game data fetched.')
if __name__=='__main__':main()
