"""Original 16px ground tiles; region props are in prop_art."""
from random import Random
from pixel_canvas import *

PALETTES=[
    ("#6d9e50","#63924a","#80ac5b","#92b866"),
    ("#51834b","#4e7847","#709a4e","#729854"),
    ("#c49157","#b17e4b","#d5a467","#a6754c"),
    ("#dcb674","#cda067","#eac78b","#bc905e"),
    ("#b2c8ce","#99afb7","#dce2dc","#c5d6d6"),
    ("#926f68","#80605c","#a88778","#ce8f62"),
    ("#28799b","#226984","#39a1bb","#72c9d3"),
    ("#a67643","#805031","#cb9c60","#694936"),
    ("#bd9c66","#ad8a55","#d0b482","#a88860"),
]
def tile(kind,v):
    rng=Random(kind*811+v*87)
    a,b,c,h=PALETTES[kind]
    im=canvas(16,16);d=draw(im);rect(d,0,0,15,15,a)
    if kind==6:
        for i in range(5):
            x=rng.randrange(0,12);y=(i*4+v*2)%16
            line(d,[(x,y),(x+3,y),(x+4,y-1),(x+7,y-1)],c)
            if i%2==0:line(d,[(x+3,y+1),(x+5,y+1)],b)
        line(d,[(2,7),(4,7),(5,6)],h)
        return im
    if kind==7:
        for y in (0,5,10,15):
            line(d,[(0,y),(15,y)],h)
            if y+1<16:line(d,[(0,y+1),(15,y+1)],c)
            x=rng.randrange(3,14)
            if y+2<16:line(d,[(x,y+2),(x,y+3)],b)
        for x in (1,14):rect(d,x,3,x,3,b);rect(d,x,13,x,13,b)
        return im
    for _ in range(14):
        x=rng.randrange(16);y=rng.randrange(16)
        rect(d,x,y,min(x+rng.randrange(1,3),15),y,rng.choice([b,c]))
    if kind in (0,1):
        for x,y in [(3,4),(12,11),(7,14)]:
            if rng.randrange(3):line(d,[(x-1,y-1),(x,y),(x,y-2),(x,y),(x+1,y-1)],b)
        if v==2:rect(d,10,5,10,5,"#f0d47a");rect(d,11,4,11,4,"#f6ead0")
        if v==3:rect(d,5,11,5,11,"#efab81")
    elif kind==4:
        line(d,[(3,4),(8,4),(9,3)],c);line(d,[(11,12),(15,12)],h)
    elif kind==5:
        line(d,[(6,7),(7,9),(10,9)],h)
    elif kind==8:
        for x,y in [(2,5),(11,11),(5,13)]:line(d,[(x,y),(x+1,y)],h)
    return im

def terrain_atlas():
    im=canvas(9*16,4*16)
    for k in range(9):
        for v in range(4):im.paste(tile(k,v),(k*16,v*16))
    return im
