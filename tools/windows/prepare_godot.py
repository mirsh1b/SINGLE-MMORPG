"""Install only the verified official editor and Windows templates for this CI user."""
from pathlib import Path
import hashlib, json, os, shutil, tempfile, urllib.request as http, zipfile
base=Path(os.environ['RUNNER_TEMP'])/'single-godot';base.mkdir(exist_ok=True)
tag='4.8-stable'
# SHA256 from the official Godot 4.8 release (independently checked in native
# Windows job 159052462377). No GitHub REST metadata quota or credentials needed.
digests={
    'Godot_v4.8-stable_win64.exe.zip':'a7e86c1dcbf8a1846f5f26c3d35a2bdd222459b5fc74c52f13f4422941e38001',
    'Godot_v4.8-stable_export_templates.tpz':'b8469c093e25fab3b78c8e3e12474cd962550116ba363eac7bb83adc9c730c78'}
def download(name):
    path=base/name
    url='https://github.com/godotengine/godot-builds/releases/download/'+tag+'/'+name
    with http.urlopen(url,timeout=300) as r,path.open('wb') as f:shutil.copyfileobj(r,f)
    with path.open('rb') as f:actual=hashlib.file_digest(f,'sha256').hexdigest()
    if actual!=digests[name]:raise RuntimeError('Invalid release asset: '+name)
    print(name,'sha256:'+actual,flush=True);return path
def extract(archive,entry,target):
    target.parent.mkdir(parents=True,exist_ok=True)
    with archive.open(entry) as src,target.open('wb') as dst:shutil.copyfileobj(src,dst)
with zipfile.ZipFile(download('Godot_v4.8-stable_win64.exe.zip')) as z:
    for name in ('Godot_v4.8-stable_win64.exe','Godot_v4.8-stable_win64_console.exe'):
        extract(z,name,base/name)
home=Path(os.environ['APPDATA'])/'Godot/export_templates/4.8.stable'
with zipfile.ZipFile(download('Godot_v4.8-stable_export_templates.tpz')) as z:
    for suffix in ('release','debug'):
        name='windows_'+suffix+'_x86_64.exe';extract(z,'templates/'+name,home/name)
with open(os.environ['GITHUB_ENV'],'a',encoding='utf-8') as f:f.write('GODOT='+str(base/'Godot_v4.8-stable_win64_console.exe')+'\n')
