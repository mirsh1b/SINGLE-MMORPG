"""Original 64px terrain sprites, intentionally integer pixels and short palettes."""
from pathlib import Path
from random import Random
import json
import sys
from PIL import Image, ImageDraw

ROOT=Path(__file__).resolve().parents[2]
CELL=(64,64); ANCHOR=(32,58)
def canvas():return Image.new("RGBA",CELL)
def draw(im):return ImageDraw.Draw(im)
def polygon(d,p,c):d.polygon(p,fill=c)
def line(d,p,c,w=1):d.line(p,fill=c,width=w)
def rect(d,xy,c):d.rectangle(xy,fill=c)
def oval(d,xy,c):d.ellipse(xy,fill=c)
def scatter(im,mask,colors,seed,count,lo=1,hi=3,tilt=False):
    """Sparse directional clusters inside an opaque shape; no alpha leakage."""
    r=Random(seed); d=draw(im); bx=mask.getbbox()
    if not bx:return
    for _ in range(count):
        x=r.randrange(bx[0],bx[2]);y=r.randrange(bx[1],bx[3])
        if not mask.getpixel((x,y)):continue
        ww=r.randint(lo,hi);hh=r.randint(1,max(1,hi-1))
        c=r.choice(colors[:max(1,len(colors)//2)] if tilt and x>29 else colors)
        for yy in range(y,min(64,y+hh)):
            for xx in range(x,min(64,x+ww)):
                if mask.getpixel((xx,yy)):d.point((xx,yy),fill=c)

WOOD=("#282a2d","#4d4136","#755943","#a47d4a","#d8b27b")
ROCK=("#263945","#455c69","#63808a","#8eaaad","#d1e4dc")
SNOW=("#8fa9b4","#bed4d6","#d9ece7","#f7f8e9")
LEAF=("#143e43","#215747","#32764b","#459053","#76ad54","#a7d464")
FROST=("#1d3e51","#30596a","#3e787c","#69a29f","#b8d5cf")
GREEN=("#163f37","#22583d","#34704c","#539758","#92b965")

def snowy_fir(silver=False):
    im=canvas();d=draw(im);rng=Random(170 if silver else 11)
    # Roots are small enough for a one-cell footprint.
    polygon(d,[(26,56),(27,50),(29,15),(35,15),(37,50),(44,57),(36,57),(32,55),(24,57)],WOOD[0])
    polygon(d,[(30,18),(33,20),(34,52),(39,56),(35,55),(32,53),(28,56),(30,51)],WOOD[2])
    line(d,[(29,51),(30,25)],WOOD[3])
    # Bottom-to-top interlocking branch fans with irregular sawtooth silhouettes.
    style=FROST if silver else ("#173a45","#25564f","#397b63","#70a386","#c9dfd4")
    tiers=[(25,21,49),(19,18,42),(12,14,34),(6,10,26),(2,6,17)]
    if silver: tiers=[(28,21,51),(23,19,45),(17,16,39),(10,12,30),(4,7,21)]
    for n,(top,half,end) in enumerate(tiers):
        cx=31+(n%2)
        pts=[(cx,top),(cx+half//3,top+7),
             (cx+half-3,end-7),(cx+half,end-3),(cx+half-2,end),
             (cx+half-7,end-2),(cx+half-10,end+2),(cx+4,end-1),
             (cx-2,end+3),(cx-8,end),(cx-12,end+1),(cx-half,end-1),
             (cx-half+3,end-5),(cx-half+5,end-7),(cx-half//3,top+8)]
        polygon(d,pts,style[0])
        inner=[(cx,top+2),(cx+half//3,top+8),(cx+half-3,end-4),
               (cx+half-4,end-2),(cx+6,end-5),(cx+1,end),(cx-6,end-4),
               (cx-half+3,end-3),(cx-half+5,end-7)]
        polygon(d,inner,style[1]);mask=Image.new("L",CELL);polygon(draw(mask),inner,255)
        polygon(d,[(cx,top+3),(cx-4,top+10),(cx-half+4,end-4),(cx-8,end-6),(cx-1,end-3)],style[2])
        scatter(im,mask,[style[0],style[2],style[2],style[3]],seed=120+n+int(silver)*15,count=half*5,hi=3,tilt=True)
        # Snow rests on raised boughs, never below the trunk or as a flat overlay.
        left=[(cx,top+4),(cx-4,top+10),(cx-half+5,end-8),(cx-7,end-11),
              (cx-half+4,end-5),(cx-6,end-7),(cx-2,end-9),(cx+1,end-8)]
        polygon(d,left,SNOW[0]);line(d,left[:3],SNOW[2]);line(d,[(cx-4,top+10),(cx-6,top+12)],SNOW[3])
        right=[(cx+2,top+7),(cx+half-4,end-7),(cx+half-7,end-4),(cx+5,end-5),(cx+4,end-8)]
        polygon(d,right,SNOW[1]);line(d,right[:2],SNOW[2])
        if n>1:line(d,[(cx,top+2),(cx+3,top+7)],SNOW[3],2)
    return im

def stone(im,x,y,w,h,snow,seed):
    """A sloped, ice-scoured stone; planes read at 1x and have mineral flecks."""
    r=Random(seed);d=draw(im)
    p=[(x,y+h-5),(x+2,y+h//3),(x+w//4,y+2),(x+w*2//3,y),
       (x+w-5,y+5),(x+w,y+h//2),(x+w-1,y+h-1),(x+w//2,y+h),(x+3,y+h-1)]
    polygon(d,p,ROCK[0])
    top=[(x+3,y+h//3),(x+w//4,y+3),(x+w*2//3,y+1),(x+w-6,y+6),
         (x+w-3,y+h//2),(x+w//2,y+h//2+2),(x+7,y+h//2)]
    polygon(d,top,ROCK[3])
    polygon(d,[(x+3,y+h//3),(x+w//2,y+h//2+2),(x+w//2-2,y+h-2),(x+4,y+h-2)],ROCK[2])
    polygon(d,[(x+w//2,y+h//2+2),(x+w-3,y+h//2),(x+w-2,y+h-2),(x+w//2-2,y+h-1)],ROCK[1])
    mask=Image.new("L",CELL);polygon(draw(mask),top,255)
    scatter(im,mask,[ROCK[2],ROCK[4],ROCK[3]],seed=seed,count=int(w*h*.4),hi=3)
    line(d,[(x+w//4,y+3),(x+w*2//3,y+1),(x+w-6,y+6)],ROCK[4])
    line(d,[(x+7,y+h//2),(x+w//2,y+h//2+2),(x+w-3,y+h//2)],ROCK[1])
    for k in range(2):
        sx=x+5+r.randrange(max(1,w//2-5));sy=y+h//2+r.randrange(max(1,h//3))
        line(d,[(sx,sy),(min(x+w-4,sx+3),sy+1)],ROCK[1])
    if snow:
        cap=[(x+3,y+h//3),(x+w//4,y+2),(x+w*2//3,y+1),(x+w-6,y+5),
             (x+w-7,y+7),(x+w//2+2,y+5),(x+w//2,y+8),(x+9,y+8),(x+6,y+h//3+1)]
        polygon(d,cap,SNOW[0]);polygon(d,cap[:4]+[(x+w//2,y+4),(x+7,y+7)],SNOW[2])
        line(d,cap[1:4],SNOW[3])
        rect(d,(x+7,y+8,x+9,y+8),SNOW[1])
    else:
        for xx in range(x+4,x+w-6,4):
            if r.random()<.78:
                yy=y+3+r.randrange(max(1,h//3));oval(d,(xx,yy,min(x+w-5,xx+5),yy+2),r.choice(GREEN[2:]))
    return im

def rocks(snow):
    im=canvas();stone(im,9,38,19,17,snow,19);stone(im,30,31,23,22,snow,29)
    stone(im,23,44,15,12,snow,39)
    return im
def ridge():
    im=canvas();stone(im,4,22,23,30,True,41);stone(im,29,5,29,49,True,58);stone(im,16,27,23,29,True,17)
    # Blue rock fractures break the huge silhouette into useful strata.
    d=draw(im);line(d,[(35,25),(40,32),(39,40),(45,48)],"#344e60");line(d,[(36,25),(41,32),(40,40),(46,48)],"#a1bdc3")
    return im

def small_herbs(style):
    im=canvas();d=draw(im);r=Random(style*31+1)
    if style==2: # reeds
        for i in range(11):
            x=20+r.randrange(26);base=50+r.randrange(7);h=9+r.randrange(16)
            dx=r.randint(-6,6);tip=x+dx
            line(d,[(x,base),(x+dx//2,base-h//2),(tip,base-h)],"#2c553f")
            line(d,[(x+1,base-1),(tip+1,base-h+1)],"#98bc65")
            if i%3==0:
                rect(d,(tip-1,base-h-3,tip+1,base-h+2),"#513a30");line(d,[(tip-1,base-h-2),(tip-1,base-h+1)],"#b5865c")
            else:line(d,[(x,base-1),(x-4,base-9),(x-7,base-12)],"#548e4e")
        return im
    if style==0: # tundra
        bloom=["#719aa9","#b79dce","#d6b8d3","#ecdada"]
        for k in range(12):
            x=r.randrange(19,47);y=r.randrange(43,55);h=r.randrange(4,9)
            line(d,[(x,y),(x-1,y-h)],"#526e67")
            oval(d,(x-3,y-3,x+3,y),"#627d78");rect(d,(x-2,y-h-1,x,y-h+1),r.choice(bloom))
        return im
    # Naturally separated flower stems rather than a solid rug.
    flowers=["#f7dd76","#f9f4d0","#9dcaf3","#e6a3b4"]
    for i in range(15):
        x=r.randrange(20,46);y=r.randrange(43,57);h=r.randint(4,8)
        line(d,[(x,y),(x-1,y-h)],LEAF[1]);line(d,[(x,y-2),(x+3,y-5)],LEAF[3])
        c=r.choice(flowers);rect(d,(x-2,y-h-1,x+1,y-h+1),c);rect(d,(x-1,y-h-1,x-1,y-h-1),"#fff5b4")
        d.point((x-1,y-h),fill="#d98f46")
    return im

def cairn():
    im=canvas()
    stone(im,19,44,26,13,True,11);stone(im,22,34,21,13,True,12);stone(im,26,27,12,10,True,13)
    return im

def fallen():
    im=canvas();d=draw(im);r=Random(12)
    polygon(d,[(3,48),(9,40),(18,40),(57,48),(59,55),(52,58),(14,51),(5,53)],WOOD[0])
    polygon(d,[(5,47),(12,42),(18,42),(55,49),(51,53),(14,47),(10,50)],WOOD[2])
    for k in range(22):
        x=r.randint(12,48);y=int(44+(x-12)*.19)+r.randrange(-1,4)
        line(d,[(x,y),(x+r.randrange(2,7),y+1)],r.choice(WOOD[1:4]))
    oval(d,(49,48,59,57),WOOD[0]);oval(d,(50,49,58,56),WOOD[4]);oval(d,(51,50,56,55),WOOD[2]);oval(d,(53,51,55,54),WOOD[3])
    for x in range(12,43,5):oval(d,(x,40+(x-12)//6,x+6,44+(x-12)//6),r.choice(GREEN[1:]))
    for x,y in ((17,49),(34,52)):
        rect(d,(x,y,x+1,y+4),WOOD[4]);oval(d,(x-2,y-2,x+3,y), "#d8a969")
    return im

def leaf_cluster(im,cx,cy,rx,ry,seed,colors=LEAF):
    d=draw(im);r=Random(seed);mask=Image.new("L",CELL);md=draw(mask)
    for i in range(10):
        x=cx+r.randrange(-rx,rx+1);y=cy+r.randrange(-ry,ry+1)
        if ((x-cx)/rx)**2+((y-cy)/ry)**2>1.3:continue
        w=r.randrange(4,9);h=r.randrange(3,6)
        oval(d,(x-w,y-h,x+w,y+h),colors[0]);oval(d,(x-w+1,y-h+1,x+w-1,y+h-1),colors[2])
        oval(md,(x-w+1,y-h+1,x+w-1,y+h-1),255)
    scatter(im,mask,list(colors[1:5])+[colors[-1]],seed=seed,count=170,hi=3,tilt=True)
    for _ in range(10):
        x=cx+r.randrange(-rx,rx+1);y=cy+r.randrange(-ry,ry+1)
        if 0<=x<64 and 0<=y<64 and mask.getpixel((x,y)):
            line(d,[(x,y),(x+1,y-1)],colors[-1])

def broad_oak():
    im=canvas();d=draw(im)
    polygon(d,[(22,57),(28,50),(29,34),(21,26),(16,19),(21,16),(34,32),(40,22),(49,13),(53,18),(40,35),(36,49),(46,57),(36,57),(33,53),(27,57)],WOOD[0])
    polygon(d,[(26,55),(30,47),(31,31),(33,35),(38,29),(40,28),(35,42),(35,50),(42,55),(36,54),(33,51),(28,55)],WOOD[2])
    line(d,[(29,52),(31,45),(32,35)],WOOD[3]);line(d,[(36,39),(42,29)],WOOD[1])
    leaf_cluster(im,16,27,11,7,86);leaf_cluster(im,46,26,10,9,36)
    leaf_cluster(im,23,16,11,8,90);leaf_cluster(im,40,13,12,7,50)
    return im

def berries():
    im=canvas();leaf_cluster(im,32,48,13,5,57)
    d=draw(im);r=Random(12)
    for _ in range(13):
        x=r.randrange(20,45);y=r.randrange(42,53)
        if im.getpixel((x,y))[3]:
            oval(d,(x-1,y-1,x+1,y+1),r.choice(["#9f3c5a","#ca5264","#50549b"]))
            d.point((x,y-1),fill="#efb2ab")
    return im

def climate_canopy(source,index,snow):
    """Derive regional materials from the original in-game canopy production
    master. Snow adheres to lit needle clusters, not trunks or shadow gaps."""
    master=Image.open(source).convert("RGBA")
    ox=index%6*48;oy=index//6*64
    part=master.crop((ox,oy,ox+48,oy+64))
    out=canvas();rng=Random(81+index)
    for y in range(56):
        for x in range(48):
            r,g,b,a=part.getpixel((x,y))
            if a<128:continue
            # Warm brown trunk is retained exactly; foliage is a climate material.
            needle=(g>=r+6 or b>r+10 or (g>=r and b>=r)) and y<52
            if needle:
                v=(r*3+g*6+b)//10
                if snow:
                    # Geometric exposure and the original upper-lit leaf colours
                    # make uneven snow fingers follow the branching silhouettes.
                    exposed=(y<3 or part.getpixel((x,max(0,y-3)))[3]<128)
                    drift=(x*17+y*11+x*y*3)%19
                    if v>108 and (exposed or (v+drift>139 and (y+(x//6)*2)%11<6)):
                        col=SNOW[min(3,max(0,(v+drift-113)//18))]
                    elif v>105:col=FROST[3]
                    elif v>73:col=FROST[2]
                    elif v>44:col=FROST[1]
                    else:col=FROST[0]
                    target=tuple(bytes.fromhex(col[1:]));rgb=tuple(round(q*.90+t*.10) for q,t in zip(target,(r,g,b)))
                else:
                    # Dark and gold-green late-summer crown variation.
                    rgb=(min(255,int(r*.92+7)),min(255,int(g*1.04+4)),int(b*.84))
                out.putpixel((x+8,y+2),(*rgb,255))
            else:out.putpixel((x+8,y+2),(r,g,b,255))
    return out

def main():
    source=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/"game/art/canopy.png"
    variants=[("white_fir",climate_canopy(source,0,True),1,1,1),("silver_spruce",climate_canopy(source,1,True),1,1,1),
        ("snow_rocks",rocks(True),2,1,1),("ridge",ridge(),3,2,1),("tundra",small_herbs(0),1,1,0),
        ("cairn",cairn(),1,1,1),("moss_rocks",rocks(False),2,1,1),("fallen_oak",fallen(),2,1,1),
        ("broadleaf",climate_canopy(source,3,False),1,1,1),("wildflowers",small_herbs(1),1,1,0),
        ("reeds",small_herbs(2),1,1,0),("berry_bush",berries(),1,1,0)]
    atlas=Image.new("RGBA",(256,192));entries=[]
    for i,(name,im,w,h,solid) in enumerate(variants):
        b=im.getbbox();assert b and b[0]>=0 and b[2]<=64 and b[3]<=59,(name,b)
        assert im.getchannel("A").getextrema()==(0,255)
        x=i%4*64;y=i//4*64;atlas.paste(im,(x,y))
        entries.append(dict(id=i,name=name,region=[x,y,64,64],anchor=list(ANCHOR),footprint=[w,h],solid=bool(solid)))
    dest=ROOT/"game/art/regions";dest.mkdir(parents=True,exist_ok=True)
    atlas.save(dest/"west_props.png",optimize=True)
    manifest={"texture":"res://art/regions/west_props.png","scale":2,"anchor_convention":"south_edge_center","sprites":entries}
    (dest/"west_props.json").write_text(json.dumps(manifest,indent=2)+"\n")
    print("verified",len(entries),"sprites",(atlas.width,atlas.height))

if __name__=="__main__":main()
