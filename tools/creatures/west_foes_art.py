"""Original 48px monster animation poses; rests and opposed leg strides."""
from pathlib import Path
from random import Random
from PIL import Image,ImageDraw
import json,sys

ROOT=Path(__file__).resolve().parents[2]
def sprite():return Image.new("RGBA",(48,48))
def draw(im):return ImageDraw.Draw(im)
def poly(d,pts,c):d.polygon(pts,fill=c)
def line(d,pts,c,w=1):d.line(pts,fill=c,width=w)
def rect(d,b,c):d.rectangle(b,fill=c)
def oval(d,b,c):d.ellipse(b,fill=c)
def shade_area(im,pts,colors,seed,count):
    d=draw(im);r=Random(seed);m=Image.new("L",im.size);poly(draw(m),pts,255);b=m.getbbox()
    for _ in range(count):
        x=r.randrange(b[0],b[2]);y=r.randrange(b[1],b[3]);c=r.choice(colors)
        if m.getpixel((x,y)):
            d.point((x,y),fill=c)
            if x+1<48 and m.getpixel((x+1,y)) and r.random()<.5:d.point((x+1,y),fill=c)

DARK="#202935";WOLF=("#3a4853","#566875","#819198","#bbc5bf","#e1dcc4")
BOAR=("#322d32","#51413d","#765543","#956d50","#b78e61")
TUSK="#e7d8ad"
def step(frame):return (0,1,-1)[frame]
def leg(d,x,y,offset,fur,near=True,hoof=False):
    """Two articulated animal limb pairs, not a cut-out foot translation."""
    end=x+offset;shade=fur[2] if near else fur[0]
    poly(d,[(x-3,y),(x+3,y),(x+2,y+5),(end+2,40),(end+4,42),(end-4,42),(end-3,39),(x-2,y+8)],DARK)
    poly(d,[(x-2,y+1),(x+2,y+1),(x+1,y+5),(end+1,39),(end+2,40),(end-2,40),(x-1,y+7)],shade)
    if hoof:rect(d,(end-2,40,end+2,41),fur[0])
    else:line(d,[(end-1,40),(end+2,40)],fur[3] if near else fur[1])

def wolf(frame):
    im=sprite();d=draw(im);s=step(frame);bob=abs(s)
    # Far feet first, then body, then near legs.
    leg(d,12,29,-3*s-1,WOLF,False);leg(d,29,27,3*s-1,WOLF,False)
    poly(d,[(14,28),(8,25),(5,25),(0,21),(2,19),(5,20),(9,18),(14,20),(18,23)],DARK)
    poly(d,[(2,21),(8,21),(10,20),(14,22),(11,25),(7,23)],WOLF[1]);line(d,[(2,20),(7,21)],WOLF[3])
    body=[(10,21-bob),(14,17-bob),(22,18-bob),(27,17-bob),(31,15-bob),
          (37,20-bob),(38,27),(34,32),(29,34),(21,31),(15,34),(9,29)]
    poly(d,body,DARK)
    inner=[(11,22-bob),(15,19-bob),(23,20-bob),(28,19-bob),(32,17-bob),
           (35,21-bob),(36,26),(33,29),(26,32),(20,28),(15,31),(11,28)]
    poly(d,inner,WOLF[2]);shade_area(im,inner,[WOLF[1],WOLF[2],WOLF[3]],112,117)
    poly(d,[(14,19-bob),(22,19-bob),(28,18-bob),(31,17-bob),(33,20-bob),(23,22),(15,22)],WOLF[3])
    poly(d,[(14,27),(21,27),(26,30),(32,28),(30,31),(23,31),(17,30)],WOLF[0])
    for x,y in [(15,22),(18,24),(22,21),(24,24),(27,22),(30,21)]:line(d,[(x,y),(x+2,y+2)],WOLF[1]);line(d,[(x,y),(x+1,y+1)],WOLF[3])
    # Jaw and long tapering muzzle; distinct ears.
    poly(d,[(29,18-bob),(29,11-bob),(30,7-bob),(33,10-bob),(35,15-bob),
           (38,13-bob),(39,10-bob),(41,13-bob),(41,18-bob),(46,21-bob),
           (46,25-bob),(42,28-bob),(39,27-bob),(36,30-bob),(32,25-bob)],DARK)
    d.polygon([(30,12-bob),(31,10-bob),(34,16-bob),(38,15-bob),(40,13-bob),
               (40,19-bob),(45,22-bob),(44,24-bob),(41,26-bob),(37,27-bob),
               (34,23-bob)],fill=WOLF[2])
    poly(d,[(33,17-bob),(36,16-bob),(39,16-bob),(40,18-bob),(37,19-bob),(34,20-bob)],WOLF[3])
    poly(d,[(35,21-bob),(40,21-bob),(44,23-bob),(42,26-bob),(38,27-bob),(35,24-bob)],WOLF[4])
    rect(d,(43,21-bob,45,22-bob),DARK);line(d,[(40,25-bob),(44,24-bob)],DARK)
    rect(d,(37,18-bob,39,19-bob),DARK);d.point((38,18-bob),fill="#f3bd56");line(d,[(31,11-bob),(32,14-bob)],"#a6807c")
    # Slanted shoulder fur and step legs last.
    line(d,[(31,21),(34,26),(32,29),(34,30)],WOLF[3],2)
    leg(d,15,29,3*s,WOLF,True);leg(d,33,27,-3*s,WOLF,True)
    return im

def boar(frame):
    im=sprite();d=draw(im);s=step(frame);bob=abs(s)
    leg(d,10,31,-3*s-1,BOAR,False,True);leg(d,28,31,3*s-1,BOAR,False,True)
    line(d,[(8,24),(3,21),(3,18),(6,17),(7,20)],DARK,2)
    body=[(7,22-bob),(10,17-bob),(15,14-bob),(18,12-bob),(21,15-bob),
          (25,12-bob),(28,15-bob),(31,14-bob),(36,19-bob),(38,23-bob),
          (36,34),(30,37),(20,36),(12,35),(6,30)]
    poly(d,body,DARK)
    inner=[(8,23-bob),(13,17-bob),(18,15-bob),(24,15-bob),(29,16-bob),
           (35,21-bob),(36,29),(33,34),(28,35),(17,34),(10,32),(8,28)]
    poly(d,inner,BOAR[2]);shade_area(im,inner,BOAR[1:],72,155)
    poly(d,[(11,19-bob),(16,17-bob),(21,17-bob),(24,14-bob),(29,17-bob),(32,20-bob),(25,22),(17,22)],BOAR[3])
    for n in range(14,32,3):line(d,[(n,16-bob),(n+2,14-bob)],BOAR[4])
    for x,y in [(11,23),(15,26),(19,23),(24,26),(29,21),(30,28)]:line(d,[(x,y),(x+2,y+2)],BOAR[1]);line(d,[(x,y-1),(x+1,y)],BOAR[4])
    # Bristly neck, erect ear, blunt pig snout and visible ivory tusk.
    poly(d,[(31,18-bob),(32,12-bob),(36,12-bob),(38,18-bob),(42,21-bob),
          (46,21-bob),(47,25-bob),(44,30-bob),(38,32-bob),(32,29-bob)],DARK)
    poly(d,[(33,19-bob),(34,14-bob),(36,15-bob),(37,19-bob),(42,23-bob),(45,23-bob),
            (45,27-bob),(42,29-bob),(37,30-bob),(34,26-bob)],BOAR[2])
    poly(d,[(34,15-bob),(36,16-bob),(35,19-bob)],BOAR[4])
    rect(d,(43,23-bob,46,27-bob),BOAR[3]);rect(d,(45,24-bob,46,25-bob),DARK)
    rect(d,(37,20-bob,39,21-bob),DARK);d.point((38,20-bob),fill="#f3b95e");line(d,[(42,24-bob),(43,23-bob)],BOAR[4])
    poly(d,[(39,29-bob),(41,29-bob),(44,27-bob),(45,24-bob),(46,25-bob),
        (45,30-bob),(43,32-bob),(40,32-bob)],DARK)
    poly(d,[(40,30-bob),(43,29-bob),(45,26-bob),(44,30-bob),(42,31-bob)],TUSK)
    leg(d,13,31,3*s,BOAR,True,True);leg(d,31,31,-3*s,BOAR,True,True)
    return im

def outlaw(frame,src):
    """New crimson regional outfit from our own ranger profile animation."""
    im=sprite();x0=(3+frame)*40;part=src.crop((x0,48,x0+40,96))
    for y in range(48):
        for x in range(40):
            r,g,b,a=part.getpixel((x,y))
            if a<128 or y<2 or y>45:continue
            if g>=r+6 and g>=b+4: # cloth material, not hair or wooden bow
                v=max(r,g,b);c=(min(255,int(v*.89+22)),int(v*.37+10),int(v*.42+15))
            else:c=(r,g,b)
            im.putpixel((x+4,y-2),(*c,255))
    # Gold pin and subtle black face wrap readable as a bandit rather than
    # a differently-coloured friendly class; no fake external art.
    d=draw(im);line(d,[(30,18),(33,18)],"#553237");rect(d,(31,18,33,19),"#633d43")
    return im

FUR=("#2a4256","#536b80","#8daab7","#c5d9d8","#ebf0e2")
ICE="#8bcbd9"
def troll(frame):
    im=sprite();d=draw(im);s=step(frame);bob=abs(s)
    # Hulking body, slightly stooped with massive hanging fists and ice crest.
    for x,dx,near in ((19,2*s,False),(29,-2*s,True)):
        poly(d,[(x-4,30),(x+4,30),(x+4+dx,38),(x+5+dx,40),
            (x+5+dx,43),(x-5+dx,43),(x-5+dx,40)],DARK)
        poly(d,[(x-3,31),(x+3,31),(x+2+dx,38),(x+4+dx,40),
            (x+4+dx,42),(x-4+dx,42),(x-3+dx,39)],FUR[2] if near else FUR[1])
        line(d,[(x-1+dx,40),(x+3+dx,40)],FUR[3])
    body=[(11,16-bob),(16,10-bob),(25,10-bob),(30,13-bob),
        (35,18-bob),(35,29),(31,35),(20,35),(15,32),(9,25)]
    poly(d,body,DARK)
    inner=[(12,17-bob),(17,11-bob),(25,12-bob),(29,14-bob),(34,19-bob),
        (33,28),(30,33),(21,33),(16,30),(11,24)]
    poly(d,inner,FUR[2]);shade_area(im,inner,[FUR[1],FUR[2],FUR[3],FUR[4]],19,165)
    poly(d,[(14,18-bob),(18,12-bob),(23,12-bob),(26,15-bob),(26,21),(22,26),(18,24)],FUR[3])
    # Back ice tusk-shape, shaggy shoulder with layered mane.
    for x,y in [(15,10),(19,7),(23,8)]:
        poly(d,[(x-2,y+6),(x,y),(x+3,y+6)],FUR[0]);line(d,[(x,y+1),(x-1,y+4)],ICE)
    # Compact fierce face protrudes forward from shaggy blue brow.
    poly(d,[(25,11-bob),(27,6-bob),(34,6-bob),(39,10-bob),(41,17-bob),
        (44,21-bob),(41,26-bob),(35,26-bob),(31,22-bob),(26,19-bob)],DARK)
    poly(d,[(27,12-bob),(29,8-bob),(34,8-bob),(38,11-bob),(40,17-bob),
        (43,21-bob),(40,24-bob),(35,24-bob),(32,21-bob),(27,18-bob)],FUR[2])
    poly(d,[(28,10-bob),(31,8-bob),(35,9-bob),(38,11-bob),(37,14-bob),(31,16-bob)],FUR[4])
    rect(d,(35,15-bob,39,17-bob),DARK);rect(d,(36,15-bob,38,16-bob),"#a3ebeb");d.point((37,16-bob),fill="#356e8f");line(d,[(35,18-bob),(37,19-bob),(38,18-bob)],FUR[3])
    rect(d,(40,20-bob,42,21-bob),FUR[1]);line(d,[(36,22-bob),(40,23-bob)],DARK);line(d,[(31,18-bob),(33,20-bob),(34,22-bob)],FUR[1])
    rect(d,(39,23-bob,40,24-bob),"#e4e6d3")
    # Both arms have solid contours; near arm and curled knuckles carry weight.
    poly(d,[(13,19),(9,19),(6,24),(5,31),(7,37+s),(13,38+s),(16,34+s),(14,28),(17,23)],DARK)
    poly(d,[(12,20),(10,21),(7,25),(7,31),(9,35+s),(12,36+s),(14,33+s),(12,28),(15,23)],FUR[3])
    line(d,[(9,25),(8,30),(10,33+s)],FUR[2],2);line(d,[(10,24),(13,26),(11,28)],FUR[1]);line(d,[(8,34+s),(9,35+s),(10,34+s)],FUR[1])
    poly(d,[(33,19-bob),(39,21-bob),(41,27),(40,33-s),(43,38-s),
        (41,42-s),(35,42-s),(32,38-s),(34,33-s),(32,28)],DARK)
    poly(d,[(34,21-bob),(38,23-bob),(39,27),(38,33-s),(41,38-s),(39,40-s),
        (36,40-s),(34,38-s),(36,33-s),(34,28)],FUR[2])
    line(d,[(36,23),(37,27),(36,32-s)],FUR[3],2);rect(d,(36,38-s,39,39-s),FUR[3]);line(d,[(35,33-s),(37,35-s),(39,34-s)],FUR[1]);line(d,[(37,40-s),(37,39-s)],DARK)
    return im

def main():
    source=Path(sys.argv[1]) if len(sys.argv)>1 else ROOT/"game/art/guild_heroes.png"
    src=Image.open(source).convert("RGBA")
    variants=[("west.grey_wolf","Серый волк",wolf),
        ("west.wild_boar","Дикий кабан",boar),
        ("west.forest_outlaw","Лесной разбойник",lambda f:outlaw(f,src)),
        ("west.frost_troll","Ледяной тролль",troll)]
    atlas=Image.new("RGBA",(144,192));meta=[]
    for row,(name,ru,gen) in enumerate(variants):
        frames=[]
        for f in range(3):
            s=gen(f);box=s.getbbox()
            assert box and 0<=box[0]<box[2]<=48 and box[1]>=0 and box[3]<=47,(name,f,box)
            assert s.getchannel("A").getextrema()==(0,255)
            frames.append(s.tobytes());atlas.paste(s,(f*48,row*48))
        assert len(set(frames))==3
        meta.append(dict(slot=row,key=name,name=ru,rect=[0,row*48,144,48]))
    dest=ROOT/"game/art/creatures";dest.mkdir(parents=True,exist_ok=True)
    atlas.save(dest/"west_foes.png",optimize=True)
    (dest/"west_foes.json").write_text(json.dumps({"texture":"res://art/creatures/west_foes.png","cell":[48,48],
          "pivot":[24,43],"facing":"right","frames":["idle","step_left","step_right"],
          "species":meta},ensure_ascii=False,indent=2)+"\n")
    print("verified 4 species, 12 distinct alpha poses, atlas 144x192")
if __name__=="__main__":main()
