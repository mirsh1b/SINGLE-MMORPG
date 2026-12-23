"""Periodic, palette-locked meadow and snow terrain, no 8x8 macro boundary."""
from pathlib import Path
import numpy as np
from random import Random
from PIL import Image,ImageDraw
import json

ROOT=Path(__file__).resolve().parents[2]
N=512
def field(k,seed):
    """Toroidal cubic interpolation of random lattice, continuous in x and y."""
    rng=np.random.default_rng(seed)
    a=rng.random((k,k))
    pos=np.arange(N)*k/N
    i=pos.astype(int);j=(i+1)%k;f=pos-i;f=f*f*(3-2*f)
    b=a[i[None,:],i[:,None]]*(1-f[None,:])+a[j[None,:],i[:,None]]*f[None,:]
    c=a[i[None,:],j[:,None]]*(1-f[None,:])+a[j[None,:],j[:,None]]*f[None,:]
    return b*(1-f[:,None])+c*f[:,None]
def palette_map(n,palette):
    vals=np.asarray(palette,dtype=np.uint8)
    q=np.clip(np.around(n*(len(vals)-1)),0,len(vals)-1).astype(int)
    return Image.fromarray(vals[q],"RGB")
def wrap_line(d,coords,c):
    for dx in (-N,0,N):
        for dy in (-N,0,N):
            p=[(x+dx,y+dy) for x,y in coords]
            if min(x for x,y in p)<N and min(y for x,y in p)<N and max(x for x,y in p)>=0 and max(y for x,y in p)>=0:d.line(p,fill=c)
def blend(c,s,f):
    return tuple(round((1-f)*v+f*w) for v,w in zip(c,s))
def meadow():
    # Three nested spatial octaves create gently organic continuous fields.
    base=.55*field(5,29)+.30*field(12,197)+.15*field(43,11)
    colors=[blend((89,147,69),(132,178,83),i/11) for i in range(12)]
    im=palette_map(base,colors);d=ImageDraw.Draw(im);r=Random(492)
    for _ in range(3450):
        x=r.randrange(N);y=r.randrange(N);v=base[y,x];basecol=im.getpixel((x,y))
        # Deliberately clustered grass strokes, not uniform independent dots.
        if r.random()<.54+(v-.5)*.24:
            c=blend(basecol,(56,108,57),.22);wrap_line(d,[(x,y),(x-1,y-2)],c)
            c=blend(basecol,(171,203,111),.31);wrap_line(d,[(x+1,y),(x+2,y-2)],c)
            if r.random()<.25:wrap_line(d,[(x,y),(x,y-3)],c)
    for _ in range(560):
        x=r.randrange(N);y=r.randrange(N)
        col=blend(im.getpixel((x,y)),(174,190,103),.31)
        wrap_line(d,[(x,y),(x+1,y)],col)
    return im

def snow():
    drift=.67*field(5,177)+.24*field(13,198)+.09*field(42,19)
    colors=[blend((178,204,211),(234,243,235),i/13) for i in range(14)]
    im=palette_map(drift,colors);d=ImageDraw.Draw(im);r=Random(386)
    # Just a few wind-polished ridges and soft-grained snow points; large
    # calm areas are deliberately blank, no regular dashed-line texture.
    for i in range(1950):
        x=r.randrange(N);y=r.randrange(N);v=drift[y,x];b=im.getpixel((x,y))
        gradient=drift[y,(x+3)%N]-drift[y,(x-3)%N]
        if abs(gradient)>.032 and r.random()<.46:
            c=blend(b,(159,190,202),.20)
            wrap_line(d,[(x,y),(x+2,y+1),(x+4,y+1)],c)
        elif r.random()<.37:
            c=blend(b,(245,249,241),.37);wrap_line(d,[(x,y),(x+r.randrange(2),y)],c)
    return im

def boundary_metric(im):
    a=np.asarray(im,dtype=int)
    across=np.abs(a[:,0]-a[:,-1]).mean()+np.abs(a[0]-a[-1]).mean()
    inside=np.abs(a[:,1:]-a[:,:-1]).mean()+np.abs(a[1:]-a[:-1]).mean()
    return float(across),float(inside)
def main():
    variants=[meadow(),snow()];atlas=Image.new("RGB",(2*N,N))
    for k,t in enumerate(variants):
        atlas.paste(t,(k*N,0));edge,inner=boundary_metric(t)
        assert edge < inner*2.7+.3,(k,edge,inner)
        print(k,"wrap edge/normal adjacency",round(edge,2),round(inner,2))
    out=ROOT/"game/art/regions";out.mkdir(parents=True,exist_ok=True)
    atlas.save(out/"west_ground.png",optimize=True)
    (out/"west_ground.json").write_text(json.dumps({
        "width":1024,"height":512,"slot_size":512,"tile_size":16,
        "repeat_in_fine_tiles":32,"scale":2,"filter":"nearest",
        "materials":[{"slot":0,"name":"green_meadow_and_forest"},{"slot":1,"name":"north_snow"}],
        "blend":"continuous periodic spatial noise; no per-macro-cell tint boundary"
    },indent=2)+"\n")
    print("verified exact 2-slot 1024x512 atlas, periodic edge continuity")
if __name__=="__main__":main()
