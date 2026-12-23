"""Build a complete ROM-free Windows-x64 portable release from a verified HD payload.

python scripts/package_portable.py --payload PATH/TO/public-payload.zip --version 1.0.3
The payload is the ROM-free input produced by the existing private HD asset pipeline.
It is not fetched, regenerated from a ROM, or committed by this script.
"""
import argparse, hashlib, html, json, os, shutil, subprocess, zipfile
from pathlib import Path

def build(payload, version, output, csc, runtime=None, achievement_sdk=None):
    root = Path(__file__).resolve().parents[1]
    output.mkdir(parents=True, exist_ok=True)
    stage = output / f'SWOS-HD-{version}-Windows-x64'
    if stage.exists():
        raise SystemExit(f'Use a fresh output directory: {stage}')
    stage.mkdir()
    with zipfile.ZipFile(payload) as src:
        assert 'private/original.live' not in src.namelist(), 'A public ROM-free payload is required'
        manifest = json.loads(src.read('manifest.json'))
        content = []
        with zipfile.ZipFile(stage/'content.zip', 'w', zipfile.ZIP_DEFLATED) as dst:
            for row in manifest['files']:
                path = Path(row['path'])
                assert not path.is_absolute() and '..' not in path.parts and ':' not in str(path)
                if row['mode'] != 'file':
                    assert row['path'].startswith('mods/2026-27-menu/game/')
                    content.append(row)
                    if row['mode'] == 'patch':
                        dst.writestr(row['entry'], src.read(row['entry']))
                elif row['path'] not in ['SWOS HD Launcher.exe', 'README.md', 'START GAME.cmd']:
                    target = stage / path
                    target.parent.mkdir(parents=True, exist_ok=True)
                    data = src.read(row['entry'])
                    assert hashlib.sha256(data).hexdigest() == row['sha256']
                    target.write_bytes(data)
            manifest['files'] = content
            # Keep the asset pipeline's generation, not this wrapper's release version.
            # A launcher-only update can then reuse an already current content build.
            dst.writestr('manifest.json', json.dumps(manifest, sort_keys=True))
    # One stable entry point handles both --prepare and --play, without running a setup exe.
    subprocess.run([str(csc), '/nologo', '/target:winexe', '/platform:x64', '/optimize+',
        '/main:Launcher', f'/out:{stage}/SWOS HD Launcher.exe',
        f'/win32icon:{root}/assets/icons/swos-original-style-v2.ico',
        f'/resource:{root}/assets/icons/swos-original-style-v2.png,swos-brand.png',
        '/reference:System.Windows.Forms.dll', '/reference:System.Drawing.dll',
        '/reference:System.IO.Compression.dll', '/reference:System.IO.Compression.FileSystem.dll',
        '/reference:System.Web.Extensions.dll', '/reference:Microsoft.CSharp.dll',
        *[str(root/'source'/f) for f in ['Launcher.cs', 'LauncherWindow.cs', 'LauncherIntegration.cs', 'PortableContent.cs', 'Installer.cs']]], check=True)
    shutil.copy2(root/'recomplauncher.json', stage/'recomplauncher.json')
    shutil.copy2(root/'docs/PERFORMANCE.md',stage/'docs/PERFORMANCE.md')
    shutil.copy2(root/'docs/PERFORMANCE-VALIDATION.json',stage/'docs/PERFORMANCE-VALIDATION.json')
    shutil.copy2(root/'docs/LAUNCHER-VALIDATION.json',stage/'docs/LAUNCHER-VALIDATION.json')
    shutil.copy2(root/'RELEASE-NOTES.md',stage/'docs/RELEASE-NOTES.md')
    if bool(runtime) != bool(achievement_sdk):
        raise SystemExit('Supply both --runtime and --achievement-sdk for the native achievement build')
    if runtime:
        for name in ['swos.exe','rexruntime.dll']:
            assert (runtime/name).is_file(), name
            shutil.copy2(runtime/name,stage/'bin-hd-menu'/name)
        notices=stage/'docs/licenses/recomp-achievements';notices.mkdir(parents=True,exist_ok=True)
        shutil.copy2(achievement_sdk/'LICENSE',notices/'LICENSE')
        for dependency in ['cjson','rcheevos']:
            folder=achievement_sdk/'sdk/third_party'/dependency
            license_file=next(p for p in folder.iterdir() if p.name.lower().startswith('license') and p.is_file())
            shutil.copy2(license_file,notices/(dependency+'-LICENSE'))
        shutil.copy2(root/'docs/ACHIEVEMENTS.md',stage/'docs/ACHIEVEMENTS.md')
        shutil.copy2(root/'docs/ACHIEVEMENTS-VALIDATION.json',stage/'docs/ACHIEVEMENTS-VALIDATION.json')
    shutil.copy2(root/'docs/RECOMPLAUNCHER.md', stage/'docs/RECOMPLAUNCHER.md')
    guide=(root/'docs/RECOMPLAUNCHER.md').read_text(encoding='utf-8')
    for name in ['INSTALLATION', 'SETUP']:
        (stage/'docs'/f'{name}.md').write_text(guide, encoding='utf-8')
        (stage/'docs'/f'{name}.html').write_text('<!doctype html><meta charset="utf-8"><title>SWOS HD portable setup</title><style>body{max-width:950px;margin:40px auto;font:17px/1.6 Segoe UI,sans-serif;padding:0 24px}pre{white-space:pre-wrap;font:inherit}</style><pre>'+html.escape(guide)+'</pre>', encoding='utf-8')
    (stage/'README.md').write_text('SWOS HD Edition '+version+'\n\nComplete ROM-free portable Windows x64 release.\nUnzip, then add this folder to RecompLauncher, or start SWOS HD Launcher.exe.\nSupply your supported original World Xbox 360 LIVE package when asked.\nSee docs/RECOMPLAUNCHER.md. No administrator access or installation is required.\n', encoding='utf-8')
    assert not (stage/'recompdata').exists()
    archive = output / f'SWOS-HD-{version}-Windows-x64.zip'
    with zipfile.ZipFile(archive, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for file in sorted(stage.rglob('*')):
            if file.is_file(): z.write(file, file.relative_to(stage).as_posix())
    checksum = hashlib.sha256(archive.read_bytes()).hexdigest()
    archive.with_suffix('.zip.sha256').write_text(checksum+'  '+archive.name+'\n', encoding='utf-8')
    print(archive)
    return stage, archive

if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--payload', type=Path, required=True)
    p.add_argument('--version', required=True)
    p.add_argument('--output', type=Path, default=Path('dist'))
    p.add_argument('--csc', type=Path, default=Path(os.environ.get('WINDIR', 'C:/Windows'))/'Microsoft.NET/Framework64/v4.0.30319/csc.exe')
    p.add_argument('--runtime',type=Path,help='Rebuilt native achievements runtime folder')
    p.add_argument('--achievement-sdk',type=Path,help='Official RecompAchievements source, including license notices')
    a = p.parse_args()
    build(a.payload, a.version, a.output, a.csc,a.runtime,a.achievement_sdk)
