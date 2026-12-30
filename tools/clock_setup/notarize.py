"""Verify Developer ID signing, notarize, staple and assess; resumable after lock/network loss."""
import argparse,json,subprocess,tempfile,time,hashlib
from pathlib import Path

def notarize(app,profile,resume=None,keychain=None,wait_seconds=5400):
    app=Path(app).resolve();record=app.parent/'notarization.json'
    auth=['--keychain-profile',profile]+(['--keychain',str(keychain)] if keychain else [])
    if wait_seconds<0:raise ValueError('wait_seconds must be nonnegative')
    info=subprocess.run(['codesign','-dv','--verbose=4',str(app)],capture_output=True,text=True,check=True)
    if 'Authority=Developer ID Application:' not in info.stderr or '(runtime)' not in info.stderr:
        raise RuntimeError('Build with MACOS_SIGNING_IDENTITY="Developer ID Application: …" first. Development/ad-hoc signatures cannot be notarized.')
    subprocess.run(['codesign','--verify','--deep','--strict',str(app)],check=True)
    digest=hashlib.sha256((app/'Contents/_CodeSignature/CodeResources').read_bytes()).hexdigest()
    if resume:
        previous=json.loads(record.read_text()) if record.exists() else {}
        if previous.get('id')!=resume:raise RuntimeError('Resume ID does not match this app’s submission record')
        if previous.get('resources_sha256')!=digest:raise RuntimeError('The app changed since submission; submit the new build instead')
        submitted=dict(previous,resources_sha256=digest)
    else:
        with tempfile.TemporaryDirectory(prefix='clock-notary-') as tmp:
            archive=Path(tmp)/'Clock.zip'
            subprocess.run(['ditto','-c','-k','--keepParent',str(app),str(archive)],check=True)
            reply=subprocess.run(['xcrun','notarytool','submit',str(archive),*auth,'--output-format','json'],capture_output=True,text=True,check=True,timeout=600)
            submitted=dict(json.loads(reply.stdout),resources_sha256=digest)
    record.write_text(json.dumps(submitted,indent=2))
    print('Apple notarization submission: '+submitted['id'],flush=True)
    deadline=time.monotonic()+wait_seconds;last=None
    while True:
        try:
            reply=subprocess.run(['xcrun','notarytool','info',submitted['id'],*auth,'--output-format','json'],capture_output=True,text=True,timeout=60)
            result=json.loads(reply.stdout) if reply.returncode==0 else {}
        except (subprocess.TimeoutExpired,json.JSONDecodeError):result={}
        status=result.get('status','Waiting for Keychain or Apple connectivity')
        if status!=last:print(status,flush=True);last=status
        if result:
            result['resources_sha256']=digest;record.write_text(json.dumps(result,indent=2))
        if status=='Accepted':break
        if status in ('Invalid','Rejected'):
            raise RuntimeError('Apple rejected submission '+submitted['id']+'; inspect its notary log with xcrun notarytool log '+submitted['id']+' --keychain-profile '+profile)
        if time.monotonic()>=deadline:raise RuntimeError('Notarization still pending. Preserve '+str(app)+' and resume with --resume-id '+submitted['id']+' (record: '+str(record)+')')
        time.sleep(min(30,max(0,deadline-time.monotonic())))
    if hashlib.sha256((app/'Contents/_CodeSignature/CodeResources').read_bytes()).hexdigest()!=digest:raise RuntimeError('The app changed while notarization was pending')
    subprocess.run(['xcrun','stapler','staple',str(app)],check=True)
    subprocess.run(['xcrun','stapler','validate',str(app)],check=True)
    subprocess.run(['spctl','--assess','--type','execute','--verbose=2',str(app)],check=True)

if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('app');p.add_argument('--profile',required=True);p.add_argument('--resume-id');p.add_argument('--keychain');p.add_argument('--wait-seconds',type=int,default=5400);a=p.parse_args();notarize(a.app,a.profile,a.resume_id,a.keychain,a.wait_seconds)
