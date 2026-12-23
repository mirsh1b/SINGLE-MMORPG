"""Prepare a real release manifest from packages already built by the project.
Offline tool: it never publishes, contacts GitHub, or makes placeholder assets.
"""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import stat
import zipfile

REPO = 'mirsh1b/SINGLE-MMORPG'  # Current confirmed GitHub slug; UI brand is SINGLE MMORPG.
VERSION = re.compile(r'^\d{1,6}\.\d{1,6}\.\d{1,6}$')
ASSET = re.compile(r'^[A-Za-z0-9][A-Za-z0-9_.-]{0,119}$')
PLATFORM = re.compile(r'^(windows|linux|darwin)-(x86_64|arm64)$')
MAX_FILE, MAX_PACKAGE = 1 << 30, 2 << 30


def digest(file):
    with open(file, 'rb') as src:
        return hashlib.file_digest(src, 'sha256').hexdigest()


def safe(member):
    p = PurePosixPath(member)
    if not member or len(member)>240 or member != str(p) or p.is_absolute() or any(ord(c)<32 or c in '\\:*?"<>|' for c in member): return False
    return all(s not in ('.','..') and s.strip()==s and not s.endswith(('.', ' ')) and not re.fullmatch(r'CON|PRN|AUX|NUL|CLOCK\$|COM[0-9]|LPT[0-9]', s.split('.')[0].upper()) for s in p.parts)


def package(file, tag, entry=None):
    file=Path(file).resolve(strict=True)
    size=file.stat().st_size
    if not file.is_file() or not ASSET.fullmatch(file.name) or not 1<=size<=MAX_PACKAGE: raise ValueError(f'Invalid asset {file.name}')
    p={'asset':file.name,'url':f'https://github.com/{REPO}/releases/download/{tag}/{file.name}', 'size':size,'sha256':digest(file)}
    if entry is None:return p
    if file.suffix.lower()!='.zip' or not safe(entry): raise ValueError('Game asset must be a ZIP with a safe entrypoint')
    with zipfile.ZipFile(file) as z:
        names=set();files={};total=0
        for f in z.infolist():
            name=f.filename.rstrip('/')
            mode=(f.external_attr>>16)&0o170000
            if not safe(name) or name.casefold() in names or mode not in (0,stat.S_IFREG,stat.S_IFDIR):raise ValueError(f'Invalid zip member: {name}')
            names.add(name.casefold())
            if f.is_dir():continue
            total+=f.file_size
            if len(names)>10000 or f.file_size>MAX_FILE or total>MAX_PACKAGE:raise ValueError('Zip safety limit exceeded')
            with z.open(f) as stream:files[name]=hashlib.file_digest(stream,'sha256').hexdigest()
        if entry not in files:raise ValueError('Game entrypoint missing')
    p.update(entrypoint=entry,files=files);return p


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tag',required=True,help='Existing/planned GitHub release tag; not created by this command')
    parser.add_argument('--game',action='append',nargs=4,metavar=('VERSION','PLATFORM','ZIP','ENTRYPOINT'),default=[])
    parser.add_argument('--launcher',action='append',nargs=3,metavar=('VERSION','PLATFORM','EXECUTABLE'),default=[])
    parser.add_argument('--out',required=True,type=Path)
    args=parser.parse_args()
    if not ASSET.fullmatch(args.tag):parser.error('Invalid tag')
    output={'schemaVersion':1,'channel':'stable'};assets=set()
    for kind in ('game','launcher'):
        for version,platform,source,*entry in getattr(args,kind):
            if not VERSION.fullmatch(version) or not PLATFORM.fullmatch(platform):parser.error('Invalid version/platform')
            component=output.setdefault(kind,{'version':version,'platforms':{}})
            if component['version']!=version or platform in component['platforms']:parser.error('Duplicate platform or inconsistent component version')
            if kind=='game' and platform.startswith('windows-') and not entry[0].lower().endswith('.exe'):parser.error('Windows entrypoint is not an executable')
            p=package(source,args.tag,*entry)
            if p['asset'] in assets or p['asset'] in ('launcher-manifest-v1.json','launcher-manifest-v1.json.sig'):parser.error('Duplicate asset')
            assets.add(p['asset']);component['platforms'][platform]=p
    if not assets:parser.error('No built asset supplied')
    args.out.parent.mkdir(parents=True,exist_ok=True)
    with args.out.open('x',encoding='utf-8') as f:json.dump(output,f,indent=2,ensure_ascii=False);f.write('\n')
    print(f'{len(assets)} real asset(s) verified; manifest written locally, nothing published.')


if __name__=='__main__':main()
