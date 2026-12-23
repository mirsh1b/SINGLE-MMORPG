"""Original menu scenery, composed from the game's own source atlases.
No text, simulated-online counters, or buttons in bitmap.
"""
from pathlib import Path
from PIL import Image,ImageDraw
from random import Random
import math,sys

ROOT=Path(__file__).resolve().parents[2]
ART=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/"game/art"
W,H=640,360;rng=Random(72)
im=Image.new("RGBA",(W,H),"#76a34f");d=ImageDraw.Draw(im)
def rect(b,c):d.rectangle(b,fill=c)
def poly(p,c):d.polygon(p,fill=c)
def line(p,c,w=1):d.line(p,fill=c,width=w)
def plant_pixel():
    x,y=rng.randrange(W),rng.randrange(H);c=rng.choice(["#719c50","#83ae5e","#679048"])
    line([(x,y),(x+1,y-2)],c)
for _ in range(220):
    x,y=rng.randrange(-40,W+40),rng.randrange(-40,H+40);rx,ry=rng.randrange(16,54),rng.randrange(10,33)
    d.ellipse((x-rx,y-ry,x+rx,y+ry),fill=rng.choice(["#6b9b50","#77a653","#7aa856","#73a04f"]))
for _ in range(5900):plant_pixel()
def center(y):return int(412+28*math.sin(y*.025)+y*.22)
def ribbon(rad,c):
    poly([(center(y)-rad,y) for y in range(-4,H+5,2)]+[(center(y)+rad,y) for y in range(H+4,-5,-2)],c)
ribbon(66,"#628449");ribbon(61,"#baa675");ribbon(56,"#62c4b8");ribbon(51,"#158da4")
for y in range(4,H,5):
    for k in range(-48,49,9):
        x=center(y)+k
        if rng.random()<.39:line([(x,y),(x+rng.randint(3,8),y)],rng.choice(["#279faf","#4ac3c2","#58d0ca","#2394a6"]))
    if y%3!=0:
        for t in (-1,1):
            x=center(y)+t*52;line([(x,y),(x-t*3,y+1)],"#d0efe1")
# Broad trail emerges into a little open bridge vista.
road=[(0,242),(165,247),(240,243),(319,214),(370,209),(510,209),(640,180)]
line(road,"#94966b",27);line(road,"#c6af7c",23)
for x in range(12,635,9):
    y=int(242 if x<170 else 243-(x-170)*.20 if x<340 else 209-(max(0,x-510)*.20))
    if abs(x-center(y))>60:
        rect((x,y,x+1,y+1),"#9e8d66")
# Bridge planks, stone/wood rail and broad uninterrupted deck.
x0=center(211)-66;x1=center(211)+66
rect((x0,189,x1,235),"#5d4035")
for x in range(x0+2,x1-1,5):
    rect((x,194,x+3,230),rng.choice(["#c28d50","#b78046","#d3a063","#be8b55"]))
    line([(x,194),(x,230)],"#e2b474")
for y in (190,231):
    rect((x0-2,y,x1+2,y+5),"#6b726e");line([(x0-1,y),(x1+1,y)],"#d3d9b8")
    for x in range(x0,x1+1,19):
        rect((x-2,y-2,x+3,y+8),"#586260");rect((x-1,y-2,x+2,y+2),"#d8ceb1")
def load(file):return Image.open(ART/file).convert("RGBA")
tree=load("canopy.png");town=load("town_landmarks.png");heroes=load("guild_heroes.png")
def cut(tex,i,w,h,cols):
    return tex.crop((i%cols*w,i//cols*h,(i%cols+1)*w,(i//cols+1)*h))
def fit(s,w,h):
    s=s.crop(s.getbbox());f=min(w/s.width,h/s.height);return s.resize((round(s.width*f),round(s.height*f)),Image.Resampling.NEAREST)
props=[]
def put(s,x,y,size):
    p=fit(s,*size);props.append((y,x,p))
# Real existing art, framed as menu illustration and never as an active screen.
put(cut(town,0,96,112,4),541,142,(98,100))
put(cut(town,1,96,112,4),344,158,(72,74))
for x,y,n in [(310,68,0),(333,85,3),(287,102,4),(554,70,0),(592,93,3),(599,135,6),
              (620,170,0),(557,301,6),(531,326,3),(610,358,5),(627,321,0),(580,351,4),
              (334,323,0),(310,355,3),(264,337,5),(353,300,6),(279,290,0),(237,316,3),
              (198,68,0),(176,107,3),(217,124,6),(140,62,1),(82,64,3),(116,117,6),
              (43,130,0),(40,309,5),(89,351,3),(126,326,0),(173,355,6)]:
    put(cut(tree,n,48,64,6),x,y,(rng.randint(33,59),rng.randint(43,72)))
for _ in range(100):
    x,y=rng.randrange(W),rng.randrange(H)
    if abs(x-center(y))<66 or abs(y-211)<22 or (x>300 and y<170):continue
    put(cut(tree,rng.choice([7,8,10,11]),48,64,6),x,y,(rng.randint(10,17),rng.randint(8,15)))
for x,y,s in [(395,214,0),(432,214,1),(458,221,2),(525,248,0),(330,217,1)]:
    put(cut(heroes,s*12,40,48,12),x,y,(18,24))
for y,x,s in sorted(props,key=lambda p:p[0]):
    sh=Image.new("RGBA",im.size);sd=ImageDraw.Draw(sh);sd.ellipse((x-s.width*.4,y-3,x+s.width*.45,y+3),fill=(28,42,37,85));im.alpha_composite(sh)
    im.alpha_composite(s,(round(x-s.width/2),y-s.height))
# A subtle pixel vignette supports UI while preserving expressive colours.
px=im.load()
for y in range(H):
    for x in range(W):
        rr,g,b,a=px[x,y];v=.10+.16*(1-x/W)+.12*((y-H*.45)/(H*.6))**2
        px[x,y]=(round(rr*(1-v)+14*v),round(g*(1-v)+24*v),round(b*(1-v)+34*v),255)
out=ROOT/"game/art/front";out.mkdir(parents=True,exist_ok=True)
im.convert("RGB").save(out/"gate_landscape.png",optimize=True)
print("menu background",im.size)
