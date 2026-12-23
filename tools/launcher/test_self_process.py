"""Real Linux old/helper/new process exercise, no remote release or fake production file."""
from pathlib import Path
import argparse,hashlib,json,os,shutil,signal,subprocess,tempfile,time,urllib.request
parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('old',type=Path);parser.add_argument('new',type=Path);args=parser.parse_args();oldBinary=args.old.resolve(strict=True);newBinary=args.new.resolve(strict=True)
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
with tempfile.TemporaryDirectory(prefix='single-self-')as tmp:
 w=Path(tmp);data=w/'data';data.mkdir();target=w/'launcher';stage=w/'.launcher-next-fixture';stage.mkdir();helper=stage/'update';shutil.copy2(oldBinary,target);shutil.copy2(newBinary,helper);old_hash=sha(target);new_hash=sha(helper);assert old_hash!=new_hash
 old=subprocess.Popen([str(target),'--no-browser','--data',str(data)],stdout=subprocess.PIPE,text=True);new_pid=None
 try:
  address=old.stdout.readline().strip();assert address.startswith('http://127.0.0.1:');origin=address.split('/')[0]+'//'+address.split('/')[2];queued=subprocess.Popen([str(helper),'--apply-update',str(target),str(data),new_hash,'0.2.0','--no-browser']);time.sleep(.7);assert queued.poll() is None and sha(target)==old_hash
  req=urllib.request.Request(address+'api/quit',data=b'{}',headers={'Origin':origin,'Content-Type':'application/json'},method='POST');urllib.request.urlopen(req,timeout=4).close();assert old.wait(timeout=6)==0;assert queued.wait(timeout=25)==0;receipt=json.loads((stage/'boot-ready').read_text());new_pid=receipt['pid'];assert receipt['version']=='0.2.0';assert sha(target)==new_hash;assert sha(w/'.launcher-prev-launcher')==old_hash;os.kill(new_pid,0)
  print('Verified: distinct old/helper/new process, no replacement while old lock held, verified new v0.2.0 startup receipt, previous executable preserved.')
 finally:
  if old.poll() is None:old.terminate();old.wait(timeout=5)
  if new_pid is not None:
   try:os.kill(new_pid,signal.SIGINT)
   except ProcessLookupError:pass
   time.sleep(.5)
