"""Original 48x48 right-facing creature frames for SINGLE MMORPG."""
from pathlib import Path
from PIL import Image, ImageDraw
import random

A = Image.new("RGBA",(144,192))
OUT = Path(__file__).resolve().parents[2]/"game/art/creatures/east_foes.png"
DARK = "#27232f"

def polygon(d,pts,fill,outline=DARK): d.polygon(pts,fill=fill,outline=outline)
def line(d,pts,fill,w=1): d.line(pts,fill=fill,width=w,joint="curve")
def ellipse(d,box,fill,outline=DARK): d.ellipse(box,fill=fill,outline=outline)

def foot(d,x,y,base,lit,facing=1):
    polygon(d,[(x-3,y-3),(x+1,y-4),(x+3,y-2),(x+5*facing,y-1),(x+4*facing,y),(x-4,y)],base)
    line(d,[(x-2,y-2),(x+3*facing,y-2)],lit)

def joint(d,pts,base,hl,w=4):
    line(d,pts,DARK,w+2)
    line(d,pts,base,w)
    line(d,[(x,y-1) for x,y in pts],hl,max(1,w//3))

def glint(d,r,x0,y0,x1,y1,pal,n):
    for _ in range(n):
        x=r.randint(x0,x1); y=r.randint(y0,y1)
        if d._image.getpixel((x,y))[3]:
            d.point((x,y),fill=r.choice(pal))

def scorpion(d,r,f):
    bob=[0,-1,0][f]
    # Far legs, alternating planted steps. Carapace faces right.
    for i in range(4):
        x=15+i*4; s=[0,(-1)**i*2,(-1)**(i+1)*2][f]
        joint(d,[(x,30+bob),(x-5+i*2,34),(x-9+i*3+s,41)],"#725137","#a9824c",2)
    # Segmented tail, arching ahead into a recognisable sting.
    tail=[(13,31+bob),(8,27+bob),(5,20+bob),(7,13+bob),(13,8+bob),(20,9+bob),(23,14+bob)]
    joint(d,tail,"#b97542","#e2ad65",5)
    for i in range(1,len(tail)-1):
        x,y=tail[i]
        line(d,[(x-2,y),(x+2,y+2)],"#714833",1)
    polygon(d,[(20,12+bob),(23,13+bob),(25,17+bob),(22,18+bob),(22,15+bob)],"#9a4f38")
    # Broad armored abdominal segments and yellow-orange chitin highlight.
    for i in range(4):
        x=13+i*5;y=30+bob
        polygon(d,[(x-4,y-4),(x,y-6),(x+4,y-2),(x+3,y+4),(x-2,y+5),(x-4,y+2)],
                ["#98623f","#bf8348","#c18d4e","#bc7544"][i])
        line(d,[(x-3,y-3),(x,y-4),(x+2,y-2)],"#f1c678")
        line(d,[(x-1,y+4),(x+2,y+3)],"#744632")
    ellipse(d,(27,25+bob,35,34+bob),"#a96a3d")
    d.point((33,27+bob),fill="#f8d78e")
    d.point((33,30+bob),fill="#221d28")
    # Pincers sit in separate facing-right arcs. Fore-claw moves with gait.
    for y,dy in [(28,0),(35,[0,1,-1][f])]:
        joint(d,[(31,y+bob),(36,y-2+dy),(39,y+dy)],"#936039","#e0a460",3)
        polygon(d,[(37,y+dy-2),(39,y+dy-5),(44,y+dy-6),(45,y+dy-3),(41,y+dy-1),
                   (45,y+dy+1),(43,y+dy+4),(38,y+dy+3)],"#ca8a50")
        line(d,[(39,y+dy-4),(43,y+dy-5)],"#f4c77c")
    for i in range(4):
        x=14+i*4; s=[0,(-1)**(i+1)*2,(-1)**i*2][f]
        joint(d,[(x,33+bob),(x-1+i,37),(x+3+i*2+s,41)],"#bd8147","#e3b46e",2)

def raider(d,r,f):
    bob=[0,-1,0][f]
    # Boots and trousers: opposing swing frames rather than sliding art.
    left=22+[0,-3,3][f]; right=28+[0,3,-3][f]
    joint(d,[(23,30+bob),(left,36),(left,41)],"#4e5056","#87816f",5)
    foot(d,left,43,"#473737","#9c7450")
    joint(d,[(27,30+bob),(right,36),(right,41)],"#70685c","#9a8b76",5)
    foot(d,right,43,"#5b402e","#c29661")
    # Hooded nomad cape, layered cloth and campaign leathers.
    polygon(d,[(14,15+bob),(22,12+bob),(26,16+bob),(23,31+bob),(13+[0,-2,2][f],39),
               (9,35),(11,24+bob)],"#7e594b")
    line(d,[(14,17+bob),(14,26+bob),(11,34)],"#ad7960",2)
    polygon(d,[(19,18+bob),(28,16+bob),(32,22+bob),(30,31+bob),(19,33+bob),(18,27+bob)],"#82705a")
    polygon(d,[(21,18+bob),(28,18+bob),(29,27+bob),(25,29+bob),(20,26+bob)],"#ac986d")
    line(d,[(20,28+bob),(31,28+bob)],"#523b2b",3)
    d.rectangle((24,27+bob,27,29+bob),fill="#d5aa62",outline=DARK)
    polygon(d,[(20,24+bob),(16,24+bob),(14,27+bob),(16,29+bob),(21,28+bob)],"#a47b4e")
    # Hood, visible glancing eye over ochre scarf.
    polygon(d,[(17,13+bob),(18,6+bob),(23,3+bob),(30,5+bob),(32,10+bob),(32,15+bob),
               (27,20+bob),(21,18+bob)],"#b49564")
    polygon(d,[(25,8+bob),(30,9+bob),(33,12+bob),(31,16+bob),(25,16+bob)],"#c99564")
    line(d,[(26,10+bob),(30,11+bob)],"#5b4439",2)
    d.point((29,11+bob),fill="#f6de97")
    polygon(d,[(23,13+bob),(32,13+bob),(31,18+bob),(25,19+bob),(21,16+bob)],"#9f4f3d")
    line(d,[(26,14+bob),(31,14+bob)],"#d38957")
    line(d,[(19,7+bob),(23,5+bob),(28,6+bob)],"#e5c78b",2)
    # Bracer, bare fingers and one distinctive curved blade.
    ax=32+[0,2,-2][f]; ay=25+[0,-2,2][f]+bob
    joint(d,[(29,21+bob),(32,24+bob),(ax+3,ay+2)],"#a67d52","#d3ae79",5)
    line(d,[(ax+1,ay),(ax+3,ay+2)],"#665254",3)
    ellipse(d,(ax+2,ay,ax+6,ay+4),"#d0a276")
    x=ax+5;y=ay+1
    polygon(d,[(x,y),(x+3,y-4),(44,y-12),(45,y-8),(44,y-3),(x+2,y+2)],
            "#9ca9ad")
    line(d,[(x+3,y-2),(43,y-8),(44,y-11)],"#d8e2d9")
    line(d,[(x-3,y-2),(x+1,y+2)],"#e0ac5f",2)

def basalt(d,r,f):
    bob=[0,-1,0][f]
    # A heavy stone body of separated angular planes, red fissures connect.
    def stone(pts,lite,mid,shadow):
        polygon(d,pts,mid); polygon(d,[pts[0],pts[1],pts[2],(pts[2][0]-2,pts[2][1]+4)],lite)
        if len(pts)>4: polygon(d,[pts[-1],pts[-2],pts[-3],(pts[-3][0]-1,pts[-3][1]-3)],shadow)
    for x,dx in [(20,[0,-2,2][f]),(30,[0,2,-2][f])]:
        polygon(d,[(x-4,30+bob),(x+3,30+bob),(x+4+dx,38),(x+7+dx,42),
                   (x-4+dx,43),(x-6+dx,39)],"#4b4857")
        line(d,[(x-3,32),(x+dx-1,39),(x+dx+3,40)],"#db633b",2)
    # Back, shoulder and torso.
    stone([(15,13+bob),(20,8+bob),(26,10+bob),(34,15+bob),(36,24+bob),
           (32,33+bob),(19,35+bob),(12,26+bob)],"#8e8086","#625561","#403a49")
    # Chest fracture.
    line(d,[(20,13+bob),(27,19+bob),(24,24+bob),(29,27+bob),(24,33+bob)],"#c24b38",3)
    line(d,[(20,13+bob),(27,19+bob),(24,24+bob),(29,27+bob),(24,33+bob)],"#ffba63")
    polygon(d,[(20,20+bob),(24,18+bob),(27,22+bob),(24,26+bob),(20,24+bob)],"#e76c38")
    d.point((24,22+bob),fill="#fff0a2")
    # Broad near arm in a moving pose, far arm visible behind.
    dx=[0,-2,2][f]
    polygon(d,[(12,17+bob),(9,17+bob),(5,26+bob),(8+dx,32),(15+dx,31),(18,23+bob)],"#635764")
    polygon(d,[(8,20+bob),(12,19+bob),(14,25+bob),(7,26+bob)],"#97858c")
    line(d,[(9,25+bob),(12,29+bob),(9+dx,31+bob)],"#e99550",2)
    polygon(d,[(31,18+bob),(37,16+bob),(42,23+bob),(43+dx,30),(38+dx,35),(32+dx,30),(29,24+bob)],"#5b505e")
    polygon(d,[(34,19+bob),(37,18+bob),(40,22+bob),(35,25+bob)],"#96828a")
    line(d,[(40,24+bob),(37,27+bob),(41+dx,30)],"#f58645",2)
    # Head: forward-set furnace eye and thick slab brow.
    polygon(d,[(23,6+bob),(29,3+bob),(36,6+bob),(39,12+bob),(36,17+bob),
               (28,15+bob),(24,11+bob)],"#786774")
    polygon(d,[(28,5+bob),(34,5+bob),(37,8+bob),(30,9+bob),(26,8+bob)],"#a08b92")
    line(d,[(30,10+bob),(36,11+bob)],"#2b2432",3)
    line(d,[(31,10+bob),(36,11+bob)],"#ff9a4d")
    d.point((35,11+bob),fill="#fff0a2")

def revenant(d,r,f):
    bob=[0,-1,0][f]
    # Tattered smoky cape and armour; a still-solid foot contact.
    polygon(d,[(16,12+bob),(23,10+bob),(29,15+bob),(26,31+bob),(24,41),
               (19,36),(14,43),(13,32),(9,39),(10,22+bob)],"#493e60")
    line(d,[(14,18+bob),(13,31),(11,35)],"#80729b",2)
    for x,dx in [(20,[0,-2,2][f]),(27,[0,2,-2][f])]:
        joint(d,[(x,29+bob),(x+dx,36),(x+dx,40)],"#575666","#8b90ac",4)
        foot(d,x+dx,43,"#3d3b51","#a7a5bd")
    # Broken shoulder plate and hollow breastplate.
    polygon(d,[(17,17+bob),(20,13+bob),(30,14+bob),(34,19+bob),(31,30+bob),
               (23,33+bob),(17,26+bob)],"#66677f")
    polygon(d,[(20,16+bob),(27,16+bob),(29,20+bob),(27,28+bob),(23,28+bob),(20,23+bob)],"#8d94ad")
    line(d,[(20,18+bob),(25,19+bob),(24,24+bob),(27,27+bob)],"#49415e",2)
    line(d,[(21,18+bob),(25,19+bob),(24,24+bob),(27,27+bob)],"#82e1c4")
    polygon(d,[(15,15+bob),(19,12+bob),(23,15+bob),(21,20+bob),(16,22+bob),(12,19+bob)],"#777d9b")
    line(d,[(15,16+bob),(19,14+bob),(21,15+bob)],"#c3c6d9")
    # Conical ruined helmet, visible skull and spectral right-facing eye.
    polygon(d,[(20,12+bob),(20,6+bob),(26,2+bob),(31,4+bob),(34,8+bob),
               (34,16+bob),(30,18+bob),(24,16+bob)],"#646381")
    line(d,[(22,7+bob),(26,4+bob),(30,5+bob)],"#a7adc4",2)
    polygon(d,[(26,9+bob),(34,10+bob),(33,15+bob),(30,17+bob),(26,15+bob)],"#393546")
    line(d,[(28,11+bob),(32,12+bob)],"#7be6c7",2)
    d.point((31,11+bob),fill="#d1ffea")
    # Sword of pale spectral metal and gauntlet.
    dx=[0,2,-2][f]; y=23+bob+[0,-1,2][f]
    joint(d,[(31,19+bob),(33,y),(35+dx,y+4)],"#6e7590","#aab4c2",4)
    ellipse(d,(33+dx,y+2,38+dx,y+7),"#858fa3")
    x=36+dx
    polygon(d,[(x,y+3),(x+3,y-2),(45,y-14),(46,y-17),(46,y-11),(43,y-4),(x+2,y+6)],"#528d91")
    line(d,[(x+2,y+2),(44,y-10),(46,y-15)],"#aef5db",2)
    line(d,[(x-3,y+2),(x+2,y+7)],"#767c9e",2)
    for x,y in [(11,29),(15,35),(31,7),(9,19)]:
        if (x+y+f)%3: d.point((x,y),fill="#8dd1ba")

for row, fn in enumerate([scorpion,raider,basalt,revenant]):
    for f in range(3):
        im=Image.new("RGBA",(48,48)); d=ImageDraw.Draw(im);r=random.Random(741+row)
        fn(d,r,f); A.paste(im,(f*48,row*48))
OUT.parent.mkdir(parents=True,exist_ok=True)
A.save(OUT,optimize=True)
