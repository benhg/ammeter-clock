"""Smoke-test a built app without Python/Arduino CLI supplied by PATH."""
import argparse
import json
import os
from pathlib import Path
import platform
import subprocess
import tempfile
import plistlib
from branding import APP_NAME,APP_VERSION,BUNDLE_IDENTIFIER

parser=argparse.ArgumentParser();parser.add_argument('--executable',type=Path);args=parser.parse_args()
root=Path(__file__).resolve().parents[2]
name=APP_NAME
system=platform.system()
folder=root/'dist-clock'/((name+'.app') if system=='Darwin' else name)
executable=folder/'Contents/MacOS'/name if system=='Darwin' else folder/(name+'.exe' if system=='Windows' else name)
manifest=root/'dist-clock/build-result.json'
build=json.loads(manifest.read_text()) if manifest.exists() else {}
if build:executable=Path(build['executable'])
if args.executable:executable=args.executable
with tempfile.TemporaryDirectory() as tmp:
    result=Path(tmp)/'result.json'
    if system=='Darwin' and not args.executable and build.get('archive'):
        archive=Path(build['archive'])
        if build.get('status') not in ('development','notarized'):
            raise RuntimeError('Mac build has not completed packaging')
        extracted=Path(tmp)/'extracted';extracted.mkdir()
        subprocess.run(['ditto','-x','-k',str(archive),str(extracted)],check=True)
        bundle=extracted/(name+'.app')
        info=plistlib.loads((bundle/'Contents/Info.plist').read_bytes())
        assert info['CFBundleName']==APP_NAME and info['CFBundleIdentifier']==BUNDLE_IDENTIFIER,info
        assert info['CFBundleShortVersionString']==APP_VERSION and info['CFBundleVersion']==APP_VERSION,info
        assert info['CFBundleIconFile']=='app-icon.icns' and (bundle/'Contents/Resources/app-icon.icns').is_file(),info
        subprocess.run(['codesign','--verify','--deep','--strict',str(bundle)],check=True)
        if build['status']=='notarized':
            subprocess.run(['xcrun','stapler','validate',str(bundle)],check=True)
            subprocess.run(['spctl','--assess','--type','execute','--verbose=2',str(bundle)],check=True)
        executable=bundle/'Contents/MacOS'/name
    env=os.environ.copy();env.pop('ARDUINO_CLI',None)
    if system=='Linux':env.setdefault('QT_QPA_PLATFORM','offscreen')
    # Frozen app must find its own CLI, never a CI runner's installation.
    subprocess.run([str(executable),'--self-test',str(result)],env=env,check=True,timeout=60)
    data=json.loads(result.read_text());assert data['frozen'] and '1.5.1' in data['cli'],data
    assert data['ui']=='native-qt' and data['name']==APP_NAME and data['icon'] and data['version']==APP_VERSION,data
print('PASS: standalone executable, bundled CLI/firmware/assets, and native Qt window')
