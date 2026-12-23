"""Original 16px ground atlas add-on. All shades stay close between variants."""
from pathlib import Path
from random import Random
import json
from pixel_canvas import *
N=16
PAL=[
 ('#7d7e65','#aaa68c','#c3bd9a','#dbcfab','#8f9077'),  # limestone
 ('#605f55','#8d8879','#a49a85','#c3b29a','#79776b'),  # worn plaza
 ('#78624b','#a79569','#bca77d','#ddc58e','#897957'),  # gravel/path
 ('#2b758f','#308caa','#42abc2','#9bd9dc','#286a89'),  # clear water
 ('#624933','#a37445','#bf9259','#d9b677','#865f3a'),  # bridge oak
 ('#477b43','#568b45','#65994d','#83ab5c','#3e713e'),  # meadow
 ('#376e42','#437b42','#528a43','#6b9b52','#315f40')   # forest
]


def cobble(p,v):
    rng=Random(170+v);im=canvas(N,N);d=draw(im);rect(d,0,0,15,15,p[0])
    # Each row has consistent seams across tile boundaries; offset alternate rows.
    for i,y in enumerate((0,4,8,12)):
        for x in range(-4+(i%2)*4,16,8):
            l=max(x,0);r=min(x+6,15)
            if r<0 or l>15 or l>r:continue
            co=rng.choices([p[1],p[2],p[4]],[4,4,1])[0]
            rect(d,l,y,r,y+2,co);line(d,[(l,y),(r,y)],p[3])
            if x+6<16:rect(d,x+6,y+1,x+6,y+2,p[4])
            if r-l>2 and rng.randrange(3)==0:rect(d,l+1,y+1,l+2,y+1,p[3])
    return im


def path(p,v):
    rng=Random(120+v);im=canvas(N,N);d=draw(im);rect(d,0,0,15,15,p[2])
    for i in range(20):
        x=rng.randrange(16);y=rng.randrange(16);r=rng.choice((0,1,1,2))
        rect(d,x,y,min(x+r,15),y,rng.choice([p[1],p[1],p[3],p[4]]))
    return im


def water(p,v):
    rng=Random(801+v);im=canvas(N,N);d=draw(im);rect(d,0,0,15,15,p[1])
    # Broken horizontal wave ribbons, tile edge preserved for shore adjacency.
    for i in range(7):
        y=(i*3+v)%16;x=rng.randrange(0,11);n=rng.randrange(3,8)
        line(d,[(x,y),(min(x+n-2,15),y),(min(x+n,15),max(0,y-1))],p[2] if i%2 else p[4])
        if i%3==0:line(d,[(x+1,y),(min(x+4,15),y)],p[3])
    for x,y in ((1,9),(12,4),(7,13)):rect(d,x,y,x,y,p[2])
    return im


def planks(p,v):
    rng=Random(v+22);im=canvas(N,N);d=draw(im);rect(d,0,0,15,15,p[1])
    for y in range(0,16,4):
        line(d,[(0,y),(15,y)],p[0]);line(d,[(0,y+1),(15,y+1)],p[2])
        for i in range(3):
            x=rng.randrange(0,13);rect(d,x,y+2,min(x+3,15),y+2,p[4] if i!=0 else p[3])
        x=(v*3+y*2+5)%16;rect(d,x,y+2,x,y+3,p[0]);rect(d,(x+2)%16,y+2,(x+2)%16,y+2,p[4])
    return im


def grass(p,v,forest=False):
    rng=Random(v+811);im=canvas(N,N);d=draw(im);rect(d,0,0,15,15,p[1])
    # Saturated blades and short moss groups; avoid conspicuous per-cell color blocks.
    for i in range(26):
        x=rng.randrange(1,15);y=rng.randrange(1,15)
        co=rng.choices([p[0],p[2],p[3],p[4]],[4,6,2,1])[0]
        if i%4==0:line(d,[(x-1,y-1),(x,y),(x+1,y-2)],co)
        else:rect(d,x,y,min(x+rng.choice((0,1)),15),y,co)
    if not forest and v in (2,6):
        x=rng.randrange(3,12);y=rng.randrange(4,12)
        for dx,dy in ((0,-1),(-1,0),(1,0),(0,1)):rect(d,x+dx,y+dy,x+dx,y+dy,'#dfd5ad')
        rect(d,x,y,x,y,'#ecc25e')
    return im


def make_atlas(out,manifest=None):
    e=[('stone_street',cobble),('stone_plaza',cobble),('gravel',path),('water_clear',water),('oak_bridge',planks),('meadow',lambda p,v:grass(p,v)),('forest_floor',lambda p,v:grass(p,v,True))]
    atlas=canvas(N*len(e),N*8);data={}
    for i,(name,fn) in enumerate(e):
        data[name]=[]
        for v in range(8):
            x=i*N;y=v*N;atlas.paste(fn(PAL[i],v),(x,y));data[name].append([x,y,N,N])
    svg(atlas,out)
    if manifest: Path(manifest).write_text(json.dumps({'texture':'res://art/district_ground.svg','scale':2,'tiles':data},indent=2)+'\n')
    return atlas

if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    make_atlas(root/'game/art/district_ground.svg',root/'game/art/district_ground.json')
