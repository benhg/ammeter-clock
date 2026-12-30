"""Build on each target OS; PyInstaller does not cross-compile."""
from pathlib import Path
import argparse
import tempfile
import platform
import plistlib
import os
import json
import subprocess
import sys
import tarfile
import zipfile
from branding import APP_NAME,APP_VERSION,ASSETS,BUNDLE_IDENTIFIER
from download_cli import download
from download_fwuploader import download as download_fwuploader

ROOT = Path(__file__).resolve().parents[2]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--reuse-tools',action='store_true',help='Local development only: use existing, previously verified .tools/package-bin binaries')
    parser.add_argument('--macos-release',action='store_true',help='Require Developer ID signing and accepted notarization; never produce an unsigned release')
    parser.add_argument('--resume-id',help='Resume previously submitted notarization rather than rebuilding')
    parser.add_argument('--resume-app',type=Path,help='Path to the exact .app submitted to Apple, from build-result.json')
    opts=parser.parse_args()
    system=platform.system()
    signing_identity=os.environ.get('MACOS_SIGNING_IDENTITY')
    notary_profile=os.environ.get('MACOS_NOTARY_PROFILE')
    notary_keychain=os.environ.get('MACOS_NOTARY_KEYCHAIN')
    if (opts.macos_release or opts.resume_id or opts.resume_app) and system!='Darwin':parser.error('Mac release options require macOS')
    if bool(opts.resume_id)!=bool(opts.resume_app):parser.error('--resume-id and --resume-app must be used together')
    if opts.macos_release or opts.resume_id:
        if not notary_profile or (not opts.resume_id and (not signing_identity or not signing_identity.startswith('Developer ID Application:'))):
            parser.error('A release build requires MACOS_SIGNING_IDENTITY (Developer ID Application) and MACOS_NOTARY_PROFILE; a resume requires the profile and exact signed app.')
    if system=='Darwin' and notary_profile and not signing_identity and not opts.resume_id:parser.error('A notarized build also needs MACOS_SIGNING_IDENTITY')
    if system=='Darwin' and signing_identity and not opts.resume_id:
        identities=subprocess.run(['security','find-identity','-v','-p','codesigning']+([notary_keychain] if notary_keychain else []),capture_output=True,text=True,check=True).stdout
        if signing_identity not in identities:parser.error('Requested signing identity/private key is not available in Keychain. Do not create a new certificate until the existing identity is checked.')
    output = ROOT/'dist-clock'
    output.mkdir(exist_ok=True)
    if not opts.resume_id:
        # Desktop/iCloud metadata can invalidate signatures during a build.
        staging=Path(tempfile.mkdtemp(prefix='ammeter-clock-build-')) if platform.system()=='Darwin' else output
        staging.mkdir(parents=True,exist_ok=True)
        binary = ROOT/'.tools/package-bin'
        if opts.reuse_tools:
            suffix='.exe' if platform.system()=='Windows' else ''
            required=['arduino-cli'+suffix,'arduino-fwuploader'+suffix,'ARDUINO-CLI-LICENSE.txt','ARDUINO-FWUPLOADER-LICENSE.txt']
            if not all((binary/name).is_file() for name in required):
                parser.error('--reuse-tools requires previously downloaded tools and licenses')
        else:
            download(binary)
            download_fwuploader(binary)
        args = [sys.executable,'-m','PyInstaller','--noconfirm','--clean','--onedir',
                '--name',APP_NAME,'--distpath',str(staging),
                '--workpath',str(ROOT/'.build-clock'),'--specpath',str(ROOT/'.build-clock'),
                '--collect-all','tzdata','--hidden-import','serial','--collect-submodules','serial',
                '--add-data',f'{ROOT/"firmware/AmmeterClock"}:firmware/AmmeterClock',
                '--add-binary',f'{binary/("arduino-cli.exe" if platform.system()=="Windows" else "arduino-cli")}:bin',
                '--add-data',f'{binary/"ARDUINO-CLI-LICENSE.txt"}:bin',
                '--add-binary',f'{binary/("arduino-fwuploader.exe" if platform.system()=="Windows" else "arduino-fwuploader")}:bin',
                '--add-data',f'{binary/"ARDUINO-FWUPLOADER-LICENSE.txt"}:bin',
                '--add-data',f'{ROOT/"tools/clock_setup/licenses"}:licenses',
                '--add-data',f'{ASSETS/"app-icon.png"}:assets']
        if platform.system() in ('Darwin','Windows'): args += ['--windowed']
        if system=='Darwin': args += ['--osx-bundle-identifier',BUNDLE_IDENTIFIER,'--icon',str(ASSETS/'app-icon.icns')]
        elif system=='Windows': args += ['--icon',str(ASSETS/'app-icon.ico')]
        if platform.system()=='Darwin' and os.environ.get('MACOS_SIGNING_IDENTITY'):
            args += ['--codesign-identity',os.environ['MACOS_SIGNING_IDENTITY']]
        args += [str(ROOT/'tools/clock_setup/native_app.py')]
        subprocess.run(args,check=True,cwd=ROOT)
    name = APP_NAME
    arch = 'arm64' if platform.machine().lower() in ('arm64','aarch64') else 'x64'
    artifact = f'clock-setup-{dict(Darwin="macOS",Windows="Windows",Linux="Linux")[system]}-{arch}'
    if system == 'Darwin':
        if not (notary_profile and (signing_identity or opts.resume_id)):
            artifact += '-unsigned-development'
        target=opts.resume_app.resolve() if opts.resume_id else staging/(name+'.app')
        executable=target/'Contents/MacOS'/name
        manifest=output/'build-result.json'
        if opts.resume_id:
            if not executable.is_file():parser.error('Resume app not found or not a clock bundle')
            actual_arches=subprocess.run(['lipo','-archs',str(executable)],capture_output=True,text=True,check=True).stdout.split()
            if actual_arches!=[platform.machine()]:parser.error('Resume the bundle on the matching architecture')
        else:
            # Set the customer-visible version in Finder before the final signature.
            plist=target/'Contents/Info.plist'
            info=plistlib.loads(plist.read_bytes())
            info.update(CFBundleShortVersionString=APP_VERSION,CFBundleVersion=APP_VERSION)
            plist.write_bytes(plistlib.dumps(info))
            # Remove only Finder/resource-fork metadata; never bypass Gatekeeper.
            subprocess.run(['chflags','-R','nohidden',str(target)],check=True)
            for attribute in ('com.apple.FinderInfo','com.apple.ResourceFork'):
                subprocess.run(['xattr','-r','-d',attribute,str(target)],capture_output=True)
            identity=signing_identity or '-'
            signing=['codesign','--force','--sign',identity]
            if identity!='-':signing+=['--options','runtime','--timestamp']
            subprocess.run(signing+[str(target)],check=True)
        subprocess.run(['codesign','--verify','--deep','--strict',str(target)],check=True)
        # Record the exact bundle before submission so a timeout never forces a rebuild.
        manifest.write_text(json.dumps(dict(executable=str(executable),app=str(target),
            status='pending-notarization' if notary_profile else 'development',
            notarization_record=str(target.parent/'notarization.json')),indent=2))
        if notary_profile:
            command=[sys.executable,str(ROOT/'tools/clock_setup/notarize.py'),str(target),'--profile',notary_profile]
            if notary_keychain:command+=['--keychain',notary_keychain]
            if opts.resume_id:command+=['--resume-id',opts.resume_id]
            subprocess.run(command,check=True)
        archive=output/(artifact+'.zip')
        # Write atomically: a failed archive must not look like a successful release.
        with tempfile.TemporaryDirectory(dir=output,prefix='archive-') as archive_tmp:
            candidate=Path(archive_tmp)/archive.name
            subprocess.run(['ditto','-c','-k','--sequesterRsrc','--keepParent',str(target),str(candidate)],check=True)
            candidate.replace(archive)
    elif system == 'Windows':
        target=output/name
        with zipfile.ZipFile(output/(artifact+'.zip'),'w',zipfile.ZIP_DEFLATED) as archive:
            for file in sorted(target.rglob('*')):
                if file.is_file(): archive.write(file,file.relative_to(output))
    else:
        target=output/name
        with tarfile.open(output/(artifact+'.tar.gz'),'w:gz') as archive: archive.add(target,arcname=name)
    executable = target/'Contents/MacOS'/name if system=='Darwin' else target/(name+'.exe' if system=='Windows' else name)
    (output/'build-result.json').write_text(json.dumps(dict(executable=str(executable),app=str(target),
        archive=str(output/(artifact+('.tar.gz' if system not in ('Darwin','Windows') else '.zip'))),
        status='notarized' if system=='Darwin' and notary_profile else 'development' if system=='Darwin' else 'built'),indent=2))
    print('SMOKE_EXECUTABLE='+str(executable))

if __name__=='__main__': main()
