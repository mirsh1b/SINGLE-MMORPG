"""Large original timber-and-stone inn. Every masonry, shingle, window and
timber piece rendered at native source pixels; no upscaled small art."""
from pathlib import Path
from random import Random
from PIL import Image,ImageDraw
import json

ROOT=Path(__file__).resolve().parents[2]
W,H=384,336; PIVOT=(192,324)
img=Image.new("RGBA",(W,H));d=ImageDraw.Draw(img);r=Random(5207)
STONE=["#32353c","#54565a","#797c77","#9b9d91","#b8bbaa","#d5d2b7","#e8ddbd"]
WOOD=["#302925","#50372d","#775033","#986a3d","#b9824b","#e0af69"]
PLASTER=["#bca77e","#cfbd96","#e0cba6","#ebd8af","#f2ddb5"]
TILES=["#16383a","#294d48","#3d6555","#557e60","#73996d","#8fb280"]

def rect(x0,y0,x1,y1,c,ctx=d):ctx.rectangle((x0,y0,x1,y1),fill=c)
def poly(p,c,ctx=d):ctx.polygon(p,fill=c)
def line(p,c,w=1,ctx=d):ctx.line(p,fill=c,width=w)
def oval(b,c,ctx=d):ctx.ellipse(b,fill=c)
def shade(c,f):
    v=[int(c[z:z+2],16) for z in (1,3,5)];return tuple(max(0,min(255,round(x*f))) for x in v)+(255,)
def grain(ctx,x0,y0,x1,y1,palette,seed,orient=0,n=None):
    rng=Random(seed);cnt=n if n else (x1-x0)*(y1-y0)//8
    for _ in range(cnt):
        x=rng.randint(x0,x1);y=rng.randint(y0,y1)
        c=rng.choice(palette);span=rng.randint(1,3)
        if orient==0:line([(x,y),(min(x+span,x1),y)],c,ctx=ctx)
        else:line([(x,y),(x,min(y+span,y1))],c,ctx=ctx)

def masonry(x0,y0,x1,y1,seed,large=False):
    rng=Random(seed);rect(x0,y0,x1,y1,STONE[0])
    row=0;ys=y0+2
    while ys<y1-2:
        hh=rng.randint(9,12) if large else rng.randint(8,10)
        xs=x0+2-(7 if row%2 else 0)
        while xs<x1-2:
            ww=rng.randint(17,25) if large else rng.randint(13,20)
            a=max(xs,x0+2);b=min(xs+ww-2,x1-2);bot=min(y1-2,ys+hh-2)
            if a+2<=b and ys+2<=bot:
                c=rng.choices(STONE[2:6],[2,4,5,1])[0]
                poly([(a+1,ys),(b-1,ys),(b,ys+1),(b,bot-1),(b-1,bot),(a+1,bot),(a,bot-1),(a,ys+1)],c)
                line([(a+2,ys),(b-2,ys)],shade(c,1.20))
                line([(a,ys+2),(a,bot-2)],shade(c,1.09))
                line([(a+2,bot),(b-1,bot)],shade(c,.75))
                line([(b,ys+1),(b,bot)],shade(c,.84))
                grain(d,a+2,ys+2,b-2,bot-1,[shade(c,.93),shade(c,1.07)],seed+xs+ys,n=max(2,(b-a)*hh//22)) if b-a>4 and bot-ys>3 else None
            xs+=ww
        ys+=hh;row+=1
    rect(x0,y0,x0+2,y1,STONE[1]);rect(x1-2,y0,x1,y1,STONE[1])
    line([(x0+2,y0+1),(x1-3,y0+1)],STONE[5])

def timber(x0,y0,x1,y1,seed,vertical=False):
    rect(x0,y0,x1,y1,WOOD[0]);rect(x0+2,y0+1,x1-2,y1-1,WOOD[2])
    if vertical:
        line([(x0+2,y0+2),(x0+2,y1-2)],WOOD[4],2)
        line([(x1-2,y0+2),(x1-2,y1-2)],WOOD[1],2)
    else:
        line([(x0+2,y0+1),(x1-2,y0+1)],WOOD[4])
        line([(x0+2,y1-1),(x1-2,y1-1)],WOOD[1])
    if x1-x0>5 and y1-y0>4:
        grain(d,x0+3,y0+2,x1-3,y1-2,[WOOD[1],WOOD[3]],seed,orient=vertical)
    for x,y in [(x0+3,y0+3),(x1-3,y1-3)]:
        rect(x,y,x+1,y+1,WOOD[5]);d.point((x+1,y+1),fill=WOOD[1])

def beam(a,b,w=9):
    line([a,b],WOOD[0],w+2);line([a,b],WOOD[2],w)
    ax,ay=a;bx,by=b;line([(ax-2,ay-1),(bx-2,by-1)],WOOD[4],2)
    line([(ax+3,ay+1),(bx+3,by+1)],WOOD[1],2)

def plaster(x0,y0,x1,y1,seed):
    c=PLASTER[2];rect(x0,y0,x1,y1,c)
    rng=Random(seed)
    for _ in range(max(90,(x1-x0)*(y1-y0)//38)):
        x=rng.randrange(x0,x1);y=rng.randrange(y0,y1)
        ww=rng.randrange(1,5);hh=rng.randrange(1,3)
        rect(x,y,min(x1,x+ww),min(y1,y+hh),rng.choice(PLASTER[1:]))
    rect(x0,y0,x1,y0+5,PLASTER[0]);line([(x0,y0+5),(x1,y0+5)],PLASTER[1]);rect(x1-3,y0+6,x1,y1,PLASTER[1])
    for _ in range(max(1,(x1-x0)//18)):
        xx=rng.randrange(x0,x1);yy=rng.randrange(y0,y1);line([(xx,yy),(min(x1,xx+2),min(y1,yy+1)),(min(x1,xx+3),min(y1,yy+3))],PLASTER[1])

def roof_poly(points,bounds,seed,muted=False):
    """Eaves: thousands of overlapping bevelled shingles clipped to a true
    planar roof silhouette. The roof does not repeat one stretched bitmap."""
    rng=Random(seed);x0,y0,x1,y1=bounds
    layer=Image.new("RGBA",(W,H));ld=ImageDraw.Draw(layer)
    palette=TILES if not muted else ["#29494c","#3b6057","#4f7662","#678f72","#8aa982","#a9bd8f"]
    poly(points,palette[1],ld)
    for row,y in enumerate(range(y0,y1+4,10)):
        x=x0-8 if row%2 else x0
        while x<x1:
            tw=rng.randint(12,17);c=rng.choices(palette[1:5],[1,4,3,2])[0]
            p=[(x+1,y),(x+tw-1,y),(x+tw,y+7),(x+tw-2,y+9),(x+1,y+9),(x,y+7)]
            poly(p,c,ld);line([(x+2,y+1),(x+tw-2,y+1)],shade(c,1.23),ctx=ld)
            line([(x+1,y+3),(x+1,y+7)],shade(c,1.07),ctx=ld)
            line([(x+1,y+8),(x+tw-2,y+8)],shade(c,.64),ctx=ld)
            line([(x+tw-1,y+2),(x+tw,y+7)],shade(c,.71),ctx=ld)
            grain(ld,x+2,y+3,x+tw-2,y+6,[shade(c,.84),shade(c,1.14)],seed+row*991+x,n=9)
            if rng.randrange(8)==0:
                for xx in range(x+3,x+tw-3,3):
                    if rng.randrange(3):rect(xx,y+2,xx+2,y+3,"#79986b",ld)
            if rng.randrange(5)==0:line([(x+3,y+1),(x+3,y+3),(x+5,y+4)],shade(c,.73),ctx=ld)
            x+=tw
    mask=Image.new("L",(W,H));poly(points,255,ImageDraw.Draw(mask))
    img.paste(layer,(0,0),mask)

def roof(x0,y0,x1,y1,peak0,peak1,seed,green=True):
    points=[(x0,y1-10),(peak0,y0),(peak1,y0),(x1,y1-10),(x1,y1),(x0,y1)]
    poly(points,TILES[0]);face=[(x0+3,y1-11),(peak0,y0+3),(peak1,y0+3),(x1-3,y1-11),(x1-3,y1-4),(x0+3,y1-4)]
    roof_poly(face,(x0,y0,x1,y1),seed,not green)
    # Right hipped plane is in shade; dither the edge in native rectangles.
    mask=Image.new("L",(W,H));poly([(peak1,y0+3),(peak1+13,y0+24),(x1-3,y1-10),(x1-3,y1-4),(peak1-13,y1-4)],90,ImageDraw.Draw(mask));shadow=Image.new("RGBA",(W,H),"#183c3e");img.paste(shadow,(0,0),mask)
    line([(x0+4,y1-12),(peak0,y0+2),(peak1,y0+2)],TILES[5],3);line([(peak1,y0+3),(x1-5,y1-11)],TILES[2],3)
    # Carved eave edge and visible rafter tails.
    rect(x0,y1-4,x1,y1+1,WOOD[0]);rect(x0+2,y1-3,x1-2,y1-2,WOOD[4])
    for x in range(x0+5,x1-5,16):rect(x,y1-1,x+3,y1+3,WOOD[1]);rect(x,y1-1,x+1,y1+2,WOOD[3])

def window(cx,top,w=33,h=47,arched=False,shutters=True,flowers=False):
    x=cx-w//2;y=top;x1=x+w-1;y1=y+h-1
    frame=[(x-3,y1+4),(x-3,y+10),(cx, y-4),(x1+3,y+10),(x1+3,y1+4)] if arched else [(x-3,y-3),(x1+3,y-3),(x1+3,y1+4),(x-3,y1+4)]
    poly(frame,WOOD[0])
    if arched:
        poly([(x-1,y1+1),(x-1,y+11),(cx,y-1),(x1+1,y+11),(x1+1,y1+1)],WOOD[4])
        poly([(x+2,y1-1),(x+2,y+12),(cx,y+2),(x1-2,y+12),(x1-2,y1-1)],"#5b3b37")
    else:
        rect(x-1,y-1,x1+1,y1+1,WOOD[4]);rect(x+2,y+2,x1-2,y1-2,"#5b3b37")
    # Amber leaded glass; faceted bright clusters and mullions.
    rows=3 if h>=28 else 2
    for j in range(rows):
        for i in range(2):
            ax=x+4+i*(w-8)//2;by=y+7+j*(h-9)//rows
            bw=(w-8)//2-2;bh=(h-9)//rows-2
            if arched and j==0:by+=4
            if bh<1 or bw<1:continue
            base=["#d8863f","#db9347","#ba753d"][(cx//8+i+j)%3]
            rect(ax,by,ax+bw,by+bh,base);rect(ax+1,by+1,ax+bw-1,by+bh-1,"#eeb85f")
            poly([(ax+1,by+1),(ax+bw-1,by+1),(ax+1,by+bh-1)],"#ffe6a0")
            line([(ax+1,by+bh-1),(ax+bw-1,by+1)],"#fce5a2");line([(ax,by+bh),(ax+bw,by+bh)],"#a46a37")
    rect(cx-1,y+4,cx+1,y1-1,WOOD[1]);line([(cx-1,y+4),(cx-1,y1-1)],WOOD[5]);rect(x+1,y1-1,x1-1,y1+1,WOOD[2])
    if shutters:
        for xx in (x-12,x1+4):
            rect(xx,y+2,xx+8,y1-1,WOOD[0]);rect(xx+1,y+3,xx+7,y1-2,"#426959")
            line([(xx+1,y+3),(xx+1,y1-2)],"#8eaf82")
            for yy in range(y+5,y1-2,8):line([(xx+1,yy),(xx+7,yy)],"#274e4a")
    rect(x-4,y1+2,x1+4,y1+5,WOOD[0]);rect(x-3,y1+2,x1+3,y1+3,WOOD[5])
    if flowers:
        rect(x-5,y1+5,x1+5,y1+13,WOOD[0]);rect(x-4,y1+6,x1+4,y1+11,WOOD[3])
        for xx in range(x-3,x1+4,3):
            yy=y1+4+r.randint(-2,1);oval((xx-2,yy-3,xx+3,yy+3),r.choice(["#3b7650","#679a54","#a0b86a"]))
            if r.random()<.70:rect(xx,yy-3,xx+2,yy-2,r.choice(["#ecd5a4","#bb6369","#da8a9b","#ffd77b"]))

def chimney(cx,top,h):
    masonry(cx-12,top,cx+12,top+h,71,True)
    rect(cx-15,top-5,cx+15,top+3,STONE[1]);rect(cx-14,top-5,cx+14,top-3,STONE[5])
    rect(cx-9,top-3,cx+9,top,STONE[0]);rect(cx-4,top-2,cx+5,top-1,"#1b2b30")
    rect(cx-14,top+h-3,cx+14,top+h,STONE[2])

def lantern(cx,y):
    # Wall bracket, amber glass lamps with one-pixel highlight ridges.
    line([(cx,y-9),(cx,y-15),(cx+5,y-15),(cx+8,y-10)],WOOD[1],2)
    poly([(cx-6,y-2),(cx,y-9),(cx+6,y-2),(cx+4,y+12),(cx-4,y+12)],WOOD[0])
    poly([(cx-4,y-1),(cx,y-5),(cx+4,y-1),(cx+3,y+10),(cx-3,y+10)],"#b86c2e")
    rect(cx-3,y+1,cx+3,y+9,"#f5ba56");rect(cx-1,y+2,cx+1,y+7,"#ffeb9c")
    line([(cx-4,y-1),(cx+4,y-1)],WOOD[5]);line([(cx,y),(cx,y+10)],"#805538")

def mug_sign():
    x,y=151,264
    line([(x+5,y-16),(x+5,y-27),(x+18,y-27)],WOOD[0],4)
    line([(x+5,y-16),(x+5,y-27),(x+18,y-27)],WOOD[4],1)
    oval((x-11,y-13,x+21,y+19),WOOD[0]);oval((x-8,y-10,x+18,y+16),WOOD[4]);oval((x-6,y-8,x+16,y+14),"#563730")
    rect(x-1,y-2,x+10,y+9,"#dba857");rect(x,y-1,x+2,y+8,"#f9d895")
    oval((x-3,y-5,x+12,y), "#f8e6ae");oval((x+9,y,x+15,y+7),"#e2af62");oval((x+10,y+1,x+13,y+5),"#563730")

def open_door():
    # Physical two-cell doorway spans x176..207 (32 native px).
    x0,x1=169,214;y0=262;y1=317;cx=192
    frame=[(x0,y1),(x0,y0+14),(x0+6,y0+5),(cx,y0),(x1-6,y0+5),(x1,y0+14),(x1,y1)]
    poly(frame,STONE[0]);poly([(172,317),(172,276),(178,269),(192,265),(205,269),(211,276),(211,317)],STONE[4])
    # Individually jointed voussoir ring.
    for points in [[(172,285),(177,285)],[(175,273),(179,277)],[(183,267),(186,272)],[(192,265),(192,272)],[(201,267),(198,272)],[(209,273),(205,277)],[(211,285),(206,285)]]:
        line(points,STONE[1],1)
    poly([(176,317),(176,278),(182,271),(192,269),(202,271),(207,278),(207,317)],"#382d29")
    # A short interior strip is actually open and aligns with the M3 floor.
    rect(179,284,204,315,"#4d3830")
    for x in range(180,205,5):
        rect(x,303,x+3,315,"#82563c");line([(x,303),(x,315)],"#b98b51")
    # No solid giant drawn door slab; slim open leaves recede into both jambs.
    poly([(176,277),(181,280),(181,314),(176,317)],WOOD[1]);poly([(207,277),(202,280),(202,314),(207,317)],WOOD[2])
    rect(177,295,178,297,WOOD[5]);rect(205,295,206,297,WOOD[5])
    for yy in (316,320,323):
        rect(167-(yy-316)//2,yy,216+(yy-316)//2,yy+1,STONE[2]);line([(168-(yy-316)//2,yy),(215+(yy-316)//2,yy)],STONE[5])

def main():
    # Entire base honest native area, southern edge pivot 192,324.
    # Dark foundation sits at the physical footprint, not outside as decoration.
    masonry(7,234,376,317,12,True)
    rect(6,315,377,322,STONE[1]);rect(7,315,376,317,STONE[5])
    # Two tall stories with a timber belt course and pale plaster panels.
    plaster(9,145,374,238,88)
    for x in (8,70,130,253,314,366):timber(x,146,x+9,238,90+x,True)
    for a,b in [((19,153),(62,229)),((62,153),(19,229)),((82,155),(122,230)),((322,153),(358,228))]:
        beam(a,b,6)
    # Center hall projects slightly from the timber facade, inviting broad entry.
    plaster(135,143,249,239,41);timber(130,142,140,242,14,True);timber(244,142,254,242,16,True)
    for y in (144,231,240):timber(7,y,376,y+7,50+y)
    for cx in (43,103,166,218,285,343):window(cx,169,29,39,False,True,cx in (43,343))
    # Stone ground-story windows separated by pilasters rather than one low wall.
    for cx in (40,99,286,344):window(cx,264,31,43,True,False,cx in (99,286))
    for x in (8,127,254,367):
        masonry(x,252,x+8,315,72+x)
    open_door()
    # Open entry with its own deep timber lintel, little copper-green canopy,
    # recessed shadow, thick posts, and weathered grey threshold. It belongs
    # to the same building footprint rather than a detached extra prop.
    rect(159,252,224,266,WOOD[0]);rect(161,253,222,265,"#654a39")
    cover=[(154,257),(164,244),(221,244),(230,257),(230,261),(154,261)]
    poly(cover,TILES[0]);roof_poly([(156,257),(166,246),(219,246),(228,257),(228,258),(156,258)],(155,245,230,260),62)
    line([(156,257),(166,246),(219,246)],TILES[4],2);rect(154,259,230,262,WOOD[0]);rect(156,259,228,260,WOOD[4])
    for xx in (158,224):
        timber(xx,265,xx+6,310,xx,True);rect(xx-1,310,xx+7,313,STONE[1]);line([(xx-1,310),(xx+7,310)],STONE[5])
    mug_sign();lantern(167,292);lantern(216,292)

    # Broad hipped roof is a distinct architectural plane, not blown-up facade.
    roof(1,25,382,147,90,294,17)
    # Side dormers add scale, light and silhouette without making extra buildings.
    for cx in (88,296):
        poly([(cx-23,100),(cx-23,73),(cx,48),(cx+23,73),(cx+23,101)],WOOD[0])
        poly([(cx-20,99),(cx-20,74),(cx,52),(cx+20,74),(cx+20,99)],PLASTER[2])
        poly([(cx-26,74),(cx,46),(cx+26,74),(cx+21,77),(cx,56),(cx-21,77)],TILES[0])
        line([(cx-25,74),(cx,47)],TILES[4],2);line([(cx,47),(cx+25,74)],TILES[2],2)
        window(cx,75,18,19,False,False,False)
        timber(cx-23,99,cx+23,102,19)
    chimney(332,13,57)
    # Grand front-facing gable over the center: full-scale original main roof.
    poly([(125,166),(125,111),(192,41),(259,111),(259,166)],WOOD[0])
    poly([(129,164),(129,114),(192,47),(255,114),(255,164)],PLASTER[2])
    # Side shingle slopes form the gable's overhang with visible trim.
    poly([(117,111),(192,32),(267,111),(260,118),(192,46),(124,118)],TILES[0])
    line([(119,111),(192,33)],TILES[3],8);line([(120,107),(192,32)],TILES[5],2)
    line([(192,33),(265,111)],TILES[1],7);line([(192,38),(262,112)],TILES[3],2)
    beam((133,112),(192,53),6);beam((192,53),(251,112),6)
    beam((192,55),(192,113),6);beam((153,111),(174,79),5);beam((231,111),(210,79),5);timber(129,113,255,120,54)
    # Center decorative sun carved into the timber gable (no extra object).
    oval((181,82,203,104),WOOD[0]);oval((184,85,200,101),WOOD[4]);oval((187,88,197,98),"#f3d09a")
    window(192,127,24,28,True,False,False)
    for xx in (141,242):timber(xx,123,xx+5,161,22+xx,True)
    timber(122,161,262,169,52)
    # Stone plinth at the real foot. Window lighting, individual shingles and
    # actual two-story proportions retain world readability at camera zoom.
    for anchor in (17,365):
        vine=Random(anchor)
        line([(anchor,286),(anchor+2,294),(anchor-1,303),(anchor+2,312)],"#3a6246",2)
        for k in range(12):
            xx=anchor+vine.randint(-4,4);yy=285+vine.randint(0,29)
            oval((xx-2,yy-2,xx+2,yy+1),vine.choice(["#3f704c","#56895b","#98b571"]))
            d.point((xx-1,yy-1),fill="#b1c48b")
    assert img.size==(384,336) and img.getbbox()[3]<=325
    out=ROOT/"game/art/interiors";out.mkdir(parents=True,exist_ok=True)
    img.save(out/"lipovets_inn_exterior.png",optimize=True)
    (out/"lipovets_inn_exterior.json").write_text(json.dumps({
        "width":384,"height":336,"pivot":[192,324],"scale":2,
        "footprint":[24,18],"source_south_door_x":[176,207],
        "collision_owner":"M3 exterior/interior native building",
        "visibility":"whole exterior hidden inside; interior rendered separately"
        },indent=2)+"\n")
    print("verified original large inn:",img.size,img.getbbox(),"footprint",24,18,"pivot",PIVOT)
if __name__=="__main__":main()
