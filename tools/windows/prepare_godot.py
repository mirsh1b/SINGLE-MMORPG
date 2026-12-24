"""Install only the verified official editor and Windows templates for this CI user."""
from pathlib import Path
import hashlib, json, os, shutil, tempfile, urllib.request as http, zipfile
base=Path(os.environ['RUNNER_TEMP'])/'single-godot';base.mkdir(exist_ok=True)
tag='4.8-stable'
req=http.Request('https://api.github.com/repos/godotengine/godot-builds/releases/tags/'+tag,headers={'User-Agent':'single-mmorpg-windows-qa'})
with http.urlopen(req,timeout=60) as response: assets={a['name']:a for a in json.load(response)['assets']}
def download(name):
    a=assets[name]; path=base/name
    with http.urlopen(a['browser_download_url'],timeout=300) as r,path.open('wb') as f:shutil.copyfileobj(r,f)
    with path.open('rb') as f:actual='sha256:'+hashlib.file_digest(f,'sha256').hexdigest()
    if not a.get('digest') or actual!=a['digest'] or path.stat().st_size!=a['size']:raise RuntimeError('Invalid release asset: '+name)
    print(name,actual,flush=True);return path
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
