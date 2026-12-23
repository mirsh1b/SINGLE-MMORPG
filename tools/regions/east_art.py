"""Original 1× pixel-art stamps; run with Pillow to reproduce east_props.png."""
from pathlib import Path
import math
import random
from PIL import Image, ImageDraw

OUT = Path(__file__).resolve().parents[2] / "game/art/regions/east_props.png"
ATLAS = Image.new("RGBA", (256, 192))
DARK = "#292431"

def begin(slot):
    im = Image.new("RGBA", (64, 64))
    return im, ImageDraw.Draw(im), random.Random(19031+slot*97)

def shadow(d, x=32, y=54, rx=21, ry=5):
    d.ellipse((x-rx, y-ry, x+rx, y+ry), fill=(24,22,25,55))
    d.ellipse((x-rx+4, y-ry+1, x+rx-4, y+ry-1), fill=(24,22,25,44))

def line(d, points, c, w=1):
    d.line(points, fill=c, width=w, joint="curve")

def poly(d, points, c, outline=None):
    d.polygon(points, fill=c, outline=outline)

def bark(d, pts, base="#855132", lit="#aa7850", width=5, edge="#3b2b29"):
    line(d,pts,edge,width+2)
    line(d,pts,base,width)
    line(d,[(x-1,y) for x,y in pts],lit,max(1,width//3))

def leaves(d,r,cx,cy,rx,ry,palette,amount):
    # Offset layers have jagged edges, dark undersides, and upward highlights.
    points=[]
    for i in range(16):
        a=i*math.tau/16
        s=r.uniform(.79,1.05)
        points.append((round(cx+rx*math.cos(a)*s),round(cy+ry*math.sin(a)*s)))
    poly(d,points,palette[0],DARK)
    for i in range(amount):
        a=r.uniform(0,math.tau); s=math.sqrt(r.random())*.78
        x=round(cx+rx*math.cos(a)*s); y=round(cy+ry*math.sin(a)*s)
        w=r.randint(2,5); h=r.randint(1,3)
        color=palette[1 if y>cy+ry*.3 else r.randrange(1,len(palette))]
        poly(d,[(x-w,y),(x-w+2,y-h),(x+w-1,y-h),(x+w,y),(x+w-2,y+h),(x,y+h)],color)

def rock(d,r,x,y,w,h,colors):
    # Top light facet, darker right and frontal faces with mineral fracture.
    x0=x-w//2; x1=x+w//2
    pts=[(x0,y-3),(x0+2,y-h+5),(x-3,y-h),(x1-4,y-h+2),
         (x1,y-6),(x1-2,y),(x-5,y+2)]
    poly(d,pts,colors[0],DARK)
    poly(d,[(x0+2,y-h+5),(x-3,y-h),(x1-5,y-h+3),(x+1,y-h//2),(x0+3,y-h//2)],colors[2])
    poly(d,[(x+1,y-h//2),(x1-5,y-h+3),(x1-1,y-6),(x1-3,y-1),(x+3,y)],colors[1])
    poly(d,[(x0+4,y-h//2+1),(x+2,y-h//2+1),(x+2,y),(x-5,y+1),(x0+1,y-3)],colors[3])
    line(d,[(x0+4,y-h+5),(x-3,y-h+2),(x1-6,y-h+4)],colors[4])
    for _ in range(max(2,w//4)):
        xx=r.randint(x0+4,x1-4); yy=r.randint(min(y-h+5,y-3),y-3)
        if r.random()<.45: line(d,[(xx,yy),(xx+1,yy)],colors[3])

def grass(d,r,x,y,n,pal):
    for _ in range(n):
        xx=x+r.randint(-9,9); yy=y+r.randint(-2,3)
        h=r.randint(3,10)
        line(d,[(xx,yy),(xx+r.randint(-1,1),yy-h//2),(xx+r.randint(-5,5),yy-h)],r.choice(pal))

def golden_tree(d,r):
    shadow(d)
    bark(d,[(32,56),(31,39),(28,29),(30,17)],width=6)
    bark(d,[(30,40),(20,30),(13,22)],width=4)
    bark(d,[(31,37),(43,27),(49,20)],width=4)
    p=["#3c4928","#687d36","#94a141","#b5b54f","#d4c667","#85863b"]
    for args in [(31,19,17,14),(15,29,12,10),(47,26,13,12),(37,31,17,10),(24,10,11,8)]:
        leaves(d,r,*args,p,34)
    for x,y in [(22,56),(40,53),(26,58)]:
        line(d,[(x,y),(32,52)],"#60442c",2)
    grass(d,r,22,54,10,["#72643a","#98914a"])

def dry_tree(d,r,black=False):
    shadow(d,rx=18)
    base,lit,edge=("#433b41","#6e5c54","#29232c") if black else ("#74513a","#b3895f","#392b2c")
    for path,w in [
        ([(32,56),(29,40),(32,29),(28,21),(33,8)],6),
        ([(30,39),(21,30),(9,26),(5,17)],4),
        ([(21,30),(25,23),(24,16)],3),
        ([(32,30),(42,23),(48,10)],4),
        ([(42,23),(54,22),(59,15)],2),
        ([(28,21),(20,11),(20,4)],3),
        ([(33,8),(42,5)],2),
        ([(29,52),(19,56),(16,57)],3),
        ([(31,52),(41,56),(47,55)],3)]:
        bark(d,path,base,lit,w,edge)
    for x,y in [(22,48),(38,49),(39,40)]: line(d,[(x,y),(x+2,y-2)],lit)
    if black:
        for i in range(7):
            x=r.randint(28,34);y=r.randint(38,52)
            line(d,[(x,y),(x+1,y+1)],r.choice(["#966044","#ce7636"]))

def scrub(d,r):
    shadow(d,rx=17,ry=3)
    grass(d,r,30,55,29,["#594931","#9d7542","#c69b57","#e1bb73"])
    for x,y,rx,ry in [(25,44,10,6),(37,47,11,7),(18,50,6,5),(47,51,7,5)]:
        leaves(d,r,x,y,rx,ry,["#535037","#797445","#978b51","#b5a370","#685e42"],14)

SAND=["#b57c49","#8a563b","#dfb376","#b48761","#f6d69d"]
BASALT=["#57515e","#383643","#817383","#685c61","#a49698"]
COAST=["#6c7373","#474e54","#a7af9c","#818b7d","#ccd1b2"]

def sandstone(d,r):
    shadow(d)
    rock(d,r,21,53,24,17,SAND);rock(d,r,41,54,26,19,SAND)
    rock(d,r,30,52,30,33,SAND)
    grass(d,r,13,56,8,["#9a7241","#d7a862"])
    grass(d,r,53,56,8,["#c09258","#edd196"])

def palm(d,r):
    shadow(d,rx=17)
    bark(d,[(32,56),(28,46),(30,34),(34,22)],"#a46f42","#d1a26a",5)
    for y,x in [(52,30),(47,28),(42,29),(37,30),(31,32),(25,33)]:
        line(d,[(x-2,y),(x+2,y+1)],"#5e4836",1)
    cx,cy=34,20
    fronds=[(5,24),(12,11),(26,4),(43,5),(57,13),(61,28),(50,36),(24,32)]
    for i,(ex,ey) in enumerate(fronds):
        mid=((cx+ex)//2,(cy+ey)//2-5)
        dx,dy=ex-cx,ey-cy
        length=math.hypot(dx,dy)
        nx,ny=-dy/length,dx/length
        p=[(cx,cy),(mid[0]+nx*5,mid[1]+ny*5),(ex,ey),(mid[0]-nx*4,mid[1]-ny*4)]
        poly(d,p,["#367349","#265d44","#4b8850"][i%3],DARK)
        line(d,[(cx,cy),mid,(ex,ey)],"#adba58",1)
        for t in (.32,.48,.64,.78):
            sx=cx+dx*t;sy=cy+dy*t-5*math.sin(t*math.pi)
            for s in (-1,1):
                line(d,[(sx,sy),(sx+nx*s*(4*(1-t)+1)+dx*.06,sy+ny*s*(4*(1-t)+1)+dy*.06)],"#79a954" if s<0 else "#4b8c4f")
    for x,y in [(30,21),(36,22),(34,25)]:
        d.ellipse((x-2,y-2,x+2,y+2),fill="#8d5734",outline="#49392f")

def yucca(d,r):
    shadow(d,rx=18,ry=3)
    # Thick silver-blue aloe and a flowering desert yucca.
    for cx,cy in [(23,55),(42,53),(32,44)]:
        for i in range(12):
            dx=r.randint(-11,11); dy=r.randint(7,22)
            end=(cx+dx,cy-dy)
            poly(d,[(cx-2,cy),end,(cx+3,cy)],r.choice(["#38685a","#5a9073","#719a7c"]),DARK)
            line(d,[(cx,cy),end],"#a4bf86")
    line(d,[(32,42),(32,28),(34,16)],"#53654c",2)
    for y in range(16,28,3):
        d.ellipse((31,y,35,y+2),fill="#d7bb79")

def reeds(d,r):
    shadow(d,rx=19,ry=3)
    for _ in range(28):
        x=r.randint(16,49);y=r.randint(52,57); dx=r.randint(-8,8);h=r.randint(7,25)
        line(d,[(x,y),(x+dx//3,y-h//2),(x+dx,y-h)],r.choice(["#416946","#72a24e","#b1b96a"]))
        if h>17 and r.random()<.42:
            line(d,[(x+dx,y-h),(x+dx,y-h+4)],"#66432b",3)
            line(d,[(x+dx-1,y-h),(x+dx-1,y-h+4)],"#a56c3b")
    rock(d,r,15,54,11,7,COAST)
    rock(d,r,49,56,10,6,COAST)

def cedar(d,r):
    shadow(d)
    bark(d,[(31,56),(31,27)],"#6e4a36","#896846",6)
    p=["#244b42","#326954","#478763","#5c9c65","#82b76a"]
    for cx,cy,rx,ry in [(32,39,23,11),(32,27,19,10),(31,17,13,9),(31,8,8,7)]:
        leaves(d,r,cx,cy,rx,ry,p,31)
    grass(d,r,43,56,8,["#569269","#9bad64"])

def basalt(d,r):
    shadow(d)
    for x,y,w,h in [(15,54,18,18),(43,54,22,27),(24,51,18,36),(34,53,18,44)]:
        rock(d,r,x,y,w,h,BASALT)
        line(d,[(x-3,y-h+6),(x-1,y-h//2),(x-3,y-4)],"#494151",1)
    for x in range(10,55,7): line(d,[(x,57),(x+3,56)],"#8c6b5b")

def embers(d,r):
    shadow(d)
    rock(d,r,19,54,20,16,BASALT);rock(d,r,40,54,24,23,BASALT)
    rock(d,r,29,50,27,24,BASALT)
    for path in [[(16,46),(23,44),(23,49),(32,48),(34,54),(41,55)],[(33,32),(39,38),(33,43)],[(9,55),(15,53)]]:
        line(d,path,"#583439",3)
        line(d,path,"#d95d35",2)
        line(d,path,"#f59e4b",1)
    for x,y in [(25,38),(31,46),(17,48)]:
        d.point((x,y),fill="#ffd482")

def driftwood(d,r):
    shadow(d,rx=20,ry=4)
    rock(d,r,16,54,20,13,COAST);rock(d,r,46,54,18,11,COAST)
    bark(d,[(16,55),(28,49),(39,47),(50,41)],"#8b7557","#c1ad79",5)
    bark(d,[(33,48),(34,41),(43,37)],"#857258","#c1ad79",3)
    for x,y in [(19,52),(23,51),(33,48),(42,45)]:
        line(d,[(x,y),(x+3,y-1)],"#d2bf98")
    grass(d,r,32,55,7,["#65866c","#a7aa77"])

FUNCS=[golden_tree,dry_tree,scrub,sandstone,palm,yucca,reeds,cedar,basalt,
       lambda d,r:dry_tree(d,r,True),embers,driftwood]
for i,func in enumerate(FUNCS):
    im,d,r=begin(i);func(d,r)
    ATLAS.paste(im,((i%4)*64,(i//4)*64))

# Canonical transparent atlas. Assets authored exclusively for SINGLE MMORPG.
OUT.parent.mkdir(parents=True,exist_ok=True)
ATLAS.save(OUT,optimize=True)
