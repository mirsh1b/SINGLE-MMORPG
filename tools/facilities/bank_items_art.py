"""Original 2D bank objects for the native always-open facility. Pixel source
at 2x in-world; exact enum order and real physical footprints in manifest."""
from pathlib import Path
from random import Random
from PIL import Image,ImageDraw
import json
ROOT=Path(__file__).resolve().parents[2]
CW,CH=96,64;SW=112;PIVOT=(56,58)
WOOD=("#332b31","#554034","#805838","#aa7b4b","#d3a26b","#f0c98e")
STEEL=("#293942","#455c69","#66808a","#8ca3a9","#bacbc7")
GOLD=("#5a4432","#96713e","#d6a959","#f4ce79","#ffe5a0")
STONE=("#41474b","#697375","#9ba39c","#c5c6b5","#e2dbc2")
CLOTH=("#422f40","#643c50","#85505e","#ab6a72")
def new():return Image.new("RGBA",(CW,CH))
def d(im):return ImageDraw.Draw(im)
def rect(g,b,c):g.rectangle(b,fill=c)
def poly(g,p,c):g.polygon(p,fill=c)
def line(g,p,c,w=1):g.line(p,fill=c,width=w)
def oval(g,b,c):g.ellipse(b,fill=c)
def grain(g,b,palette,seed,n,vertical=False):
    r=Random(seed);x0,y0,x1,y1=b
    for _ in range(n):
        x=r.randrange(x0,x1+1);y=r.randrange(y0,y1+1);s=r.randrange(1,4)
        line(g,[(x,y),(x,min(y+s,y1))] if vertical else [(x,y),(min(x+s,x1),y)],r.choice(palette))
def bolt(g,x,y):
    rect(g,(x-1,y-1,x+1,y+1),GOLD[0]);rect(g,(x-1,y-1,x,y),GOLD[2]);g.point((x-1,y-1),fill=GOLD[4])

def ledger(g,x,y):
    poly(g,[(x,y+1),(x+6,y),(x+10,y+2),(x+10,y+7),(x+5,y+5),(x,y+6)],WOOD[0])
    poly(g,[(x+1,y+1),(x+5,y),(x+5,y+5),(x+1,y+5)],"#e5d3aa")
    poly(g,[(x+6,y+1),(x+9,y+2),(x+9,y+6),(x+6,y+5)],"#f6e5c4")
    line(g,[(x+2,y+2),(x+4,y+2)],WOOD[3]);line(g,[(x+7,y+3),(x+8,y+3)],WOOD[3])
    line(g,[(x+7,y+5),(x+8,y+5)],WOOD[3])

def coin(g,x,y):
    oval(g,(x-2,y-2,x+2,y+1),GOLD[0]);oval(g,(x-1,y-2,x+1,y),GOLD[3])
    g.point((x-1,y-2),fill=GOLD[4]);line(g,[(x,y-1),(x,y)],GOLD[1])

def walnut_box(g,x0,y0,x1,y1,seed):
    # Front raised wood panel; layered shaded moulding, not a flat rectangle.
    rect(g,(x0,y0,x1,y1),WOOD[0]);rect(g,(x0+1,y0+1,x1-1,y1-1),WOOD[2])
    line(g,[(x0+1,y0+1),(x1-1,y0+1)],WOOD[4])
    line(g,[(x0+2,y1-1),(x1-2,y1-1)],WOOD[1])
    if x1-x0>=6 and y1-y0>=6:rect(g,(x0+3,y0+3,x1-3,y1-3),WOOD[1])
    if x1-x0>=8 and y1-y0>=8:rect(g,(x0+4,y0+4,x1-4,y1-4),WOOD[3])
    if x1-x0>8 and y1-y0>8:grain(g,(x0+4,y0+4,x1-4,y1-4),[WOOD[2],WOOD[4]],seed,8)

def cashier():
    im=new();g=d(im)
    # Centre opening is 23 source pixels. The two real panes do not mask the
    # character in the middle, so approaching either side remains readable.
    for x0,x1 in ((9,35),(61,87)):
        rect(g,(x0,20,x1,40),STEEL[0]);rect(g,(x0+1,21,x1-1,39),STEEL[1])
        # Truly transparent holes between bars, not a transparent solid filled panel.
        for x in range(x0+3,x1-2,5):
            rect(g,(x,23,min(x+2,x1-1),37),(0,0,0,0))
        rect(g,(x0,19,x1,22),GOLD[0]);rect(g,(x0+1,19,x1-1,20),GOLD[2])
        rect(g,(x0,35,x1,37),GOLD[1])
        for x in (x0,x1):rect(g,(x-1,18,x+1,38),STEEL[0]);rect(g,(x,19,x,35),GOLD[3])
        for x in (x0,x1):oval(g,(x-2,16,x+2,20),GOLD[0]);oval(g,(x-1,16,x+1,18),GOLD[3])
    # Wide stone plinth and solid low counter, facing south.
    poly(g,[(8,45),(12,37),(84,37),(88,45),(88,57),(8,57)],WOOD[0])
    poly(g,[(10,44),(14,37),(82,37),(86,44)],WOOD[4])
    line(g,[(11,43),(85,43)],WOOD[5]);line(g,[(13,37),(83,37)],WOOD[2])
    grain(g,(16,38,78,42),[WOOD[3],WOOD[5]],44,48)
    for i,x in enumerate((10,26,42,58,74)):walnut_box(g,x,46,x+12,55,i+5)
    rect(g,(8,55,88,57),STONE[0]);line(g,[(9,55),(87,55)],STONE[3])
    ledger(g,18,37);ledger(g,68,37)
    for x,y in ((45,40),(48,41),(50,39)):coin(g,x,y)
    return im

def safe():
    im=new();g=d(im)
    # 2×2 base is 32 native px. Strong top plane/door divisions distinguish
    # an iron security cabinet from a wood chest.
    poly(g,[(31,25),(36,17),(60,17),(65,25),(65,58),(31,58)],STEEL[0])
    poly(g,[(32,25),(37,18),(59,18),(64,25)],STEEL[3])
    line(g,[(37,18),(59,18),(64,25)],STEEL[4])
    rect(g,(33,26,63,56),STEEL[2]);rect(g,(58,26,63,56),STEEL[1])
    rect(g,(35,28,58,54),STEEL[0]);rect(g,(37,30,56,52),STEEL[1])
    line(g,[(37,30),(56,30),(56,52)],STEEL[3])
    for x,y in [(38,32),(55,32),(38,50),(55,50)]:bolt(g,x,y)
    oval(g,(41,35,54,48),STEEL[0]);oval(g,(43,37,52,46),STEEL[3]);oval(g,(45,39,50,44),STEEL[0])
    line(g,[(47,37),(47,46)],GOLD[2]);line(g,[(43,41),(52,41)],GOLD[2]);oval(g,(46,40,49,43),GOLD[3])
    rect(g,(35,55,61,57),STEEL[0]);line(g,[(35,55),(61,55)],STEEL[3])
    grain(g,(34,27,62,54),[STEEL[1],STEEL[2]],9,18)
    return im

def clerks_desk():
    im=new();g=d(im)
    poly(g,[(31,40),(36,33),(60,33),(65,40),(65,53),(62,57),(59,57),(57,49),
             (39,49),(37,57),(32,57),(30,52)],WOOD[0])
    poly(g,[(32,39),(36,34),(60,34),(64,39)],WOOD[4])
    line(g,[(33,39),(63,39)],WOOD[5]);grain(g,(37,35,60,38),[WOOD[3],WOOD[5]],26,16)
    walnut_box(g,32,41,64,49,6)
    rect(g,(33,50,37,56),WOOD[2]);rect(g,(60,50,63,56),WOOD[2])
    ledger(g,39,34);rect(g,(57,35,60,37),STEEL[0]);rect(g,(57,34,59,35),STEEL[3])
    line(g,[(58,35),(61,28)],"#e6dfc7")
    return im

def vault():
    im=new();g=d(im)
    # 3×2 wall safe. It remains opaque and visibly locked; this sprite is
    # intentionally not a false extra traversal doorway.
    poly(g,[(23,20),(29,13),(67,13),(73,20),(73,58),(23,58)],STONE[0])
    poly(g,[(24,20),(30,14),(66,14),(72,20)],STONE[3])
    rect(g,(25,22,71,56),STONE[2]);rect(g,(27,23,69,55),STONE[3])
    rect(g,(29,24,67,55),STEEL[0]);rect(g,(31,26,65,53),STEEL[2])
    line(g,[(32,26),(64,26)],STEEL[4]);line(g,[(65,27),(65,53)],STEEL[1])
    oval(g,(33,27,63,55),STEEL[0]);oval(g,(35,29,61,53),STEEL[3]);oval(g,(38,32,58,50),STEEL[1])
    oval(g,(41,34,55,48),STEEL[0]);oval(g,(43,36,53,46),STEEL[2])
    # Gold wheel and lock hub.
    for a,b in [((48,34),(48,48)),((41,41),(55,41)),((43,36),(53,46)),((43,46),(53,36))]:line(g,[a,b],GOLD[2],2)
    oval(g,(45,38,51,44),GOLD[0]);oval(g,(46,39,50,43),GOLD[3])
    for x,y in [(29,25),(67,25),(29,53),(67,53),(38,31),(58,31),(38,51),(58,51)]:bolt(g,x,y)
    rect(g,(25,56,71,57),STONE[0]);line(g,[(26,56),(70,56)],STONE[4])
    return im

def chest():
    im=new();g=d(im)
    # Low sloped deposit box with brass hinges and physical lock.
    poly(g,[(30,43),(35,37),(61,37),(66,43),(66,56),(63,58),(33,58),(30,55)],WOOD[0])
    poly(g,[(32,43),(36,38),(60,38),(64,43)],WOOD[4])
    line(g,[(34,42),(62,42)],WOOD[5])
    for x in range(35,62,5):line(g,[(x,38),(x-2,42)],WOOD[3])
    walnut_box(g,31,44,65,56,11)
    for x in (34,61):
        rect(g,(x-1,39,x+2,56),GOLD[0]);rect(g,(x,39,x+1,55),GOLD[2])
        line(g,[(x,40),(x,55)],GOLD[3]);bolt(g,x,48)
    rect(g,(43,43,53,51),GOLD[0]);rect(g,(44,44,52,50),GOLD[2])
    oval(g,(47,45,49,47),WOOD[0]);rect(g,(48,47,48,49),WOOD[0])
    return im

def bench():
    im=new();g=d(im)
    # 2x1 actual bench, not a queue stanchion or decorative solid wall.
    rect(g,(30,38,66,50),WOOD[0]);rect(g,(32,39,64,47),WOOD[3])
    line(g,[(32,39),(64,39)],WOOD[5])
    for x in (35,46,57):walnut_box(g,x,41,x+7,47,x)
    poly(g,[(30,52),(34,46),(62,46),(66,52),(66,55),(30,55)],WOOD[0])
    poly(g,[(32,51),(36,47),(60,47),(64,51)],CLOTH[2])
    line(g,[(35,48),(61,48)],CLOTH[3]);line(g,[(32,52),(64,52)],CLOTH[0])
    for x in (32,61):rect(g,(x,54,x+3,57),WOOD[0]);rect(g,(x+1,54,x+2,56),WOOD[4])
    return im

def main():
    variants=[("bar",cashier(),5,1),("fireplace",safe(),2,2),("table",clerks_desk(),2,1),
        ("wardrobe",vault(),3,2),("cask",chest(),2,1),("bench",bench(),2,1)]
    atlas=Image.new("RGBA",(SW*3,CH*2));manifest=[]
    for i,(name,im,w,h) in enumerate(variants):
        b=im.getbbox();assert b and b[0]>0 and b[2]<CW and b[1]>0 and b[3]<=59,(name,b)
        assert im.getchannel("A").getextrema()==(0,255)
        x=i%3*SW;y=i//3*CH;atlas.paste(im,(x+8,y))
        manifest.append(dict(slot=i,enum=name,region=[x,y,SW,CH],pivot=list(PIVOT),footprint=[w,h]))
    out=ROOT/"game/art/facilities";out.mkdir(parents=True,exist_ok=True)
    atlas.save(out/"bank_items.png",optimize=True)
    (out/"bank_items.json").write_text(json.dumps({"texture":"res://art/facilities/bank_items.png","scale":2,
        "filter":"nearest","anchor":"south_edge_center","sprites":manifest},indent=2)+"\n")
    print("verified 6 opaque/transparent enum-mapped items, 336x128")
if __name__=="__main__":main()
