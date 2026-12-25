"""Original 48x48 pixel RPG ability atlas. Authored for SINGLE MMORPG.
Twenty stable native class/skill IDs. No third-party artwork or dependencies beyond Pillow.
"""
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont
import json, math, random
ROOT=Path(__file__).resolve().parents[2]
N=48
DEEP='#111625'; BLACK='#100e19'; SILVER='#a8b7b9'; WHITE='#fff6d8'
def P(d,pts,color): d.polygon(pts,fill=color)
def L(d,pts,color,w=1): d.line(pts,fill=color,width=w)
def E(d,x,y,rx,ry,c): d.ellipse((x-rx,y-ry,x+rx,y+ry),fill=c)
def pix(d,x,y,c):d.point((x,y),fill=c)
def star(d,x,y,c=WHITE,r=2):
    L(d,[(x-r,y),(x+r,y)],c);L(d,[(x,y-r),(x,y+r)],c);pix(d,x,y,'#ffffff')
def background(n):
    a=Image.new('RGBA',(N,N),(0,0,0,0));d=ImageDraw.Draw(a)
    hues=[(119,52,30),(38,76,108),(109,71,29),(129,42,22),
          (41,95,85),(52,93,33),(106,62,24),(120,60,26),
          (122,34,26),(24,75,117),(42,92,60),(34,80,115),
          (32,78,122),(54,100,61),(77,93,65),(120,60,37),(109,36,49),(137,78,40),(145,56,28),(95,92,74)]
    r,g,b=hues[n];rng=random.Random(92031+n)
    for y in range(3,45):
      for x in range(3,45):
        glow=max(0,1-math.hypot((x-25)/27,(y-22)/29))
        grit=rng.choice((0,0,0,1,1,2,-1))
        v=.15+.58*glow
        pix(d,x,y,(int(8+r*v+grit),int(10+g*v+grit),int(16+b*v+grit),255))
    # Forged bevel: cut corners, two-step rim with class glint.
    L(d,[(1,45),(1,3),(3,1),(44,1),(46,3),(46,44),(44,46),(3,46),(1,44)],'#10131b')
    L(d,[(2,44),(2,4),(4,2),(43,2)],'#85837a')
    L(d,[(3,43),(3,5),(5,3),(42,3)],'#4a4b53')
    L(d,[(45,4),(45,43),(43,45),(4,45)],'#323543')
    L(d,[(44,5),(44,42),(42,44),(5,44)],'#0b1019')
    for x,y in [(4,4),(43,4),(4,43),(43,43)]:
        pix(d,x,y,'#a79a79');pix(d,x+1,y+1,'#302b2d')
    return a,d
def slash(d,pts,c1,c2,c3):
    P(d,pts,c1)
    # stepped nested slash along first curved edge 
    L(d,pts[:4],c2,3);L(d,pts[:4],c3)
def local(origin,angle):
    co=math.cos(angle);si=math.sin(angle)
    return lambda x,y:(round(origin[0]+x*co-y*si),round(origin[1]+x*si+y*co))
def sword(d,origin=(19,28),ang=-math.pi/4):
    # coords along blade local x; forged blade, bright fuller, crossguard, leather grip.
    t=local(origin,ang);p=lambda pts,c:P(d,[t(*v) for v in pts],c)
    l=lambda pts,c,w=1:L(d,[t(*v) for v in pts],c,w)
    p([(-15,-4),(-12,-5),(-10,-3),(-5,-3),(-5,-7),(-2,-8),(1,-7),(0,-5),(25,-4),(30,0),(25,4),(0,5),(1,7),(-2,8),(-5,7),(-5,3),(-10,3),(-12,5),(-15,4)],BLACK)
    p([(0,-4),(24,-3),(28,0),(24,3),(0,4)],'#5d758c')
    p([(0,-4),(24,-3),(28,0),(1,0)],'#dce5df')
    p([(1,-2),(24,-2),(26,0),(1,0)],'#faf5e0')
    p([(2,1),(22,1),(25,0),(22,3),(2,4)],'#8babbc')
    l([(1,0),(25,0)],'#41546c')
    p([(-5,-6),(-2,-7),(-1,-5),(-1,5),(-2,7),(-5,6)],'#ad7138')
    l([(-4,-6),(-2,-5),(-2,5)],'#ffdc86',2)
    l([(-5,5),(-2,6)],'#65412f')
    p([(-13,-2),(-5,-2),(-5,2),(-13,2)],'#6a3726')
    for x in [-12,-10,-8,-6]:l([(x,-2),(x+1,2)],'#bd8150')
    p([(-15,-3),(-12,-3),(-11,0),(-12,3),(-15,3),(-16,0)],'#b0874f')
    l([(-15,-2),(-13,-2),(-12,0)],'#ffe99f')
def shield(d,origin=(23,21),angle=0,cl='blue'):
    t=local(origin,angle); p=lambda pts,c:P(d,[t(*v) for v in pts],c);l=lambda pts,c,w=1:L(d,[t(*v) for v in pts],c,w)
    palette={'blue':('#1d4e87','#3576b4','#4e97c6','#163454'),
             'red':('#892f2c','#c44c35','#db7250','#47282c'),
             'ward':('#286b9c','#4cadcc','#9be9e6','#173f69')}[cl]
    p([(-15,-13),(0,-17),(15,-13),(16,2),(11,11),(0,20),(-11,11),(-16,2)],BLACK)
    p([(-14,-12),(0,-16),(14,-12),(14,2),(10,10),(0,18),(-10,10),(-14,2)],'#647983')
    p([(-13,-11),(0,-15),(13,-11),(13,1),(9,9),(0,17),(-9,9),(-13,1)],'#d9dbcc')
    p([(-10,-9),(0,-12),(10,-9),(10,1),(7,8),(0,13),(-7,8),(-10,1)],palette[0])
    p([(-10,-9),(0,-12),(0,13),(-7,8),(-10,1)],palette[1])
    p([(0,-12),(10,-9),(10,1),(7,8),(0,13)],palette[3])
    p([(-9,-7),(-2,-9),(-2,-1),(-7,5),(-9,0)],palette[2])
    # Gilded medieval fleur-cross with shaped ends, inlaid and shadowed.
    p([(-2,-8),(0,-11),(2,-8),(2,-3),(6,-3),(8,-1),(6,2),(2,2),(2,7),(0,10),(-2,7),(-2,2),(-6,2),(-8,-1),(-6,-3),(-2,-3)],'#6b4829')
    p([(-1,-7),(0,-9),(1,-7),(1,-2),(5,-2),(6,-1),(5,1),(1,1),(1,6),(0,8),(-1,6),(-1,1),(-5,1),(-6,-1),(-5,-2),(-1,-2)],'#eed18a')
    l([(-1,-7),(-1,-2),(-5,-2)],'#fff0ba')
    l([(-12,-11),(0,-14),(12,-11)],'#fff3dc')
    l([(11,-8),(11,2),(7,9),(0,15)],'#758b9a')
    for x,y in [(-11,-9),(11,-9),(-11,1),(11,1),(0,15)]:l([(x,y),(x+1,y)],'#e9d8a8')
def horn(d):
    # curved hunting horn, broad engraved flared bell and looped body.
    P(d,[(5,33),(7,27),(10,26),(14,28),(20,25),(25,19),(23,13),(25,8),(29,6),(39,7),(42,10),(41,19),(36,23),(33,29),(25,37),(14,42),(8,40)],BLACK)
    P(d,[(8,32),(10,29),(14,31),(20,29),(26,24),(30,17),(25,12),(28,8),(36,10),(38,17),(34,23),(29,31),(22,35),(13,39),(9,37)],'#9b632d')
    P(d,[(10,30),(14,33),(20,31),(27,25),(31,20),(34,15),(35,18),(33,23),(27,30),(20,34),(13,37),(10,35)],'#eac36c')
    P(d,[(11,31),(13,32),(19,30),(26,24),(29,22),(25,28),(19,32),(13,35)],'#fff0aa')
    E(d,33,13,9,7,'#764223');E(d,33,12,8,6,'#edc16e');E(d,33,12,6,4,'#593724');E(d,34,13,4,3,'#211622');L(d,[(27,8),(32,6),(37,8)],'#fff1b3',2)
    L(d,[(10,30),(12,32),(13,37)],'#f5cd7c',2)
    L(d,[(18,31),(20,35)],'#6b442b',2);L(d,[(24,27),(26,31)],'#916036',2)
    L(d,[(7,30),(5,31),(4,35),(6,38),(9,37)],'#eac981',2)
    for a in range(3):
      L(d,[(14+a*3,9+a),(11+a*2,15+a*2),(11+a*2,20+a)],['#ffcc7b','#c18b49','#8b5933'][a],2)
def arrow(d,x0,y0,x1,y1,color='#f5cb91',feather='#bcefe7'):
    angle=math.atan2(y1-y0,x1-x0);t=local((x0,y0),angle);length=round(math.hypot(x1-x0,y1-y0))
    p=lambda pts,c:P(d,[t(*q) for q in pts],c);l=lambda pts,c,w=1:L(d,[t(*q) for q in pts],c,w)
    l([(0,0),(length,0)],BLACK,5);l([(1,0),(length-6,0)],'#8b5a35',3);l([(1,-1),(length-6,-1)],color)
    p([(length-10,-5),(length,0),(length-10,5),(length-8,0)],BLACK)
    p([(length-9,-3),(length-1,0),(length-8,3),(length-7,0)],'#94b9c8')
    p([(length-9,-3),(length-1,0),(length-7,0)],'#f4f4da')
    p([(0,-5),(10,-2),(6,0),(10,2),(0,5),(3,0)],BLACK)
    p([(1,-4),(8,-2),(5,0),(8,2),(1,4),(3,0)],feather)
    l([(1,-3),(6,-1)],WHITE)
def bow(d):
    P(d,[(8,38),(18,40),(28,35),(37,25),(40,15),(38,7),(32,5),(32,9),(35,14),(33,23),(25,31),(17,35),(10,36)],BLACK)
    L(d,[(9,37),(17,38),(27,33),(35,24),(38,15),(36,8),(33,7)],'#90532f',4)
    L(d,[(9,36),(17,36),(26,31),(34,23),(37,15),(35,8)],'#e6b369',2)
    L(d,[(10,36),(14,25),(33,7)],'#d8dac4')
    L(d,[(24,32),(29,27)],'#b78d59',3);L(d,[(25,31),(29,27)],'#fff0af')
def flame(d):
    P(d,[(4,36),(9,31),(5,27),(13,24),(10,17),(19,20),(20,12),(28,14),(32,5),(41,8),(44,16),(40,27),(36,34),(29,38),(18,40),(8,43),(13,36)],'#9c3025')
    P(d,[(5,37),(12,29),(10,27),(18,24),(16,18),(23,21),(26,13),(33,9),(39,11),(42,17),(39,26),(33,32),(26,35),(16,35),(9,40),(14,34)],'#eb5630')
    P(d,[(10,35),(18,27),(23,25),(22,20),(30,15),(36,14),(40,18),(38,25),(31,31),(24,32),(16,31)],'#ff9b37')
    P(d,[(17,31),(23,27),(23,23),(30,18),(35,17),(38,20),(35,26),(30,30),(24,30)],'#ffde7a')
    P(d,[(24,26),(26,21),(31,19),(35,20),(34,24),(30,27)],'#fff5c3')
    for x,y,c in [(8,19,'#ff9947'),(12,12,'#ffc752'),(19,9,'#ff7950'),(41,32,'#ed7936'),(6,29,'#ffe58e')]:star(d,x,y,c,1)
def ellipse_arc(d,box,start,end,c,w):d.arc(box,start,end,fill=c,width=w)
def crystal(d,x,y,rx,ry):
    P(d,[(x,y-ry),(x+rx,y-2),(x+rx-2,y+ry//2),(x,y+ry),(x-rx,y+ry//2),(x-rx,y-3)],'#183251')
    P(d,[(x,y-ry+1),(x+rx-1,y-2),(x,y+ry-1),(x-rx+1,y+ry//2),(x-rx+1,y-3)],'#82d9e7')
    P(d,[(x,y-ry+1),(x,y+2),(x-rx+1,y-3)],'#effdf3')
    P(d,[(x,y+2),(x+rx-1,y-2),(x,y+ry-1)],'#3f8bb7')
    L(d,[(x,y-ry+1),(x+rx-1,y-2),(x,y+2)],'#d8ffef')
def link(d,x,y,rot=0):
    t=local((x,y),rot);pts=[(-6,-4),(-3,-6),(4,-6),(7,-3),(7,3),(4,5),(-3,5),(-6,2),(-6,-4)]
    L(d,[t(*v) for v in pts],'#16273d',4);L(d,[t(*v) for v in pts],'#8cb9ca',2);L(d,[t(*v) for v in pts[:4]],'#effbdf')
def render(n):
    a,d=background(n)
    if n==0:
      slash(d,[(6,29),(7,17),(17,9),(31,5),(43,12),(29,9),(17,15),(11,23)],'#a33a2a','#fb8635','#ffdb80')
      sword(d,(19,28));star(d,36,9,WHITE,2);star(d,11,15,'#ffc763',1)
    elif n==1:
      for r,c in [(18,'#275e85'),(16,'#3692b1')]:ellipse_arc(d,(24-r,23-r,24+r,23+r),195,340,c,2)
      shield(d,(24,21));star(d,11,13,'#dcfff6',2);star(d,39,26,'#a7e6fb',1)
    elif n==2:horn(d);star(d,39,7,'#fff2a1',2)
    elif n==3:
      for p in [[(29,21),(43,14),(33,23),(43,24),(33,27),(42,37),(27,30)],[(36,15),(42,9),(39,19)]]:P(d,p,'#d8522e')
      P(d,[(28,23),(43,19),(34,26),(42,32),(29,28)],'#ffc45f')
      shield(d,(18,24),-.40,'red');star(d,37,23,'#fff5b9',4);star(d,40,9,'#f9ba68',1)
    elif n==4:
      L(d,[(8,39),(23,25),(41,7)],'#287c9c',6);L(d,[(10,39),(28,22),(42,6)],'#7bf5e9',2)
      bow(d);arrow(d,12,36,41,7);star(d,40,7,WHITE,2)
    elif n==5:
      for x,y in [(9,35),(16,27),(23,21),(31,12)]:
        L(d,[(x-4,y-4),(x,y),(x+4,y-2)],'#174c3e',4)
      arrow(d,7,39,41,7,'#d6b66f','#aad87b')
      for x,y in [(15,30),(22,23),(29,16)]:
        L(d,[(x-7,y-3),(x-3,y-5),(x+1,y),(x+4,y+1),(x+5,y-3)],'#367748',3)
        P(d,[(x-5,y-4),(x-9,y-7),(x-3,y-6)],'#e0e995')
        P(d,[(x+4,y),(x+8,y-5),(x+8,y-1)],'#b8e967')
      star(d,40,8,'#d6fa9c',2)
    elif n==6:
      E(d,30,18,14,14,'#291c25'); E(d,30,18,13,13,'#a76835'); E(d,30,18,11,11,'#e1ba7a')
      for y in range(9,29,5):L(d,[(21,y),(38,y)],'#b98349')
      E(d,30,18,9,9,'#8a392c');E(d,30,18,6,6,'#e2c47e');E(d,30,18,3,3,'#b34c37')
      arrow(d,7,39,30,18,'#e7d19c','#c5b98a');star(d,30,18,'#fff6b8',3)
    elif n==7:
      arrow(d,7,38,27,19,'#deb56e','#f3c68c')
      arrow(d,12,9,25,20,'#a88a5a','#bcb7a4')
      arrow(d,29,23,41,35,'#9b7954','#bcb7a4')
      P(d,[(22,22),(30,17),(42,8),(33,22),(39,23),(29,27),(26,35),(25,26),(15,30)],'#d77d32')
      star(d,27,22,'#fff3ac',5);star(d,37,12,'#ffcb78',2)
    elif n==8:flame(d)
    elif n==9:
      E(d,24,24,19,19,'#234463');ellipse_arc(d,(6,6,42,42),0,359,'#69bfd5',2);ellipse_arc(d,(8,8,40,40),30,340,'#3b829c',1)
      for i in range(8):
        ang=i*math.pi/4;x=round(24+17*math.sin(ang));y=round(24+17*math.cos(ang));star(d,x,y,'#b8f5e1',1)
      P(d,[(24,8),(36,17),(33,29),(24,38),(15,29),(12,17)],'#102a52')
      P(d,[(24,10),(34,18),(30,29),(24,35),(18,29),(14,18)],'#499fca')
      P(d,[(24,10),(24,23),(14,18)],'#d9ffed')
      P(d,[(24,10),(34,18),(24,23)],'#95e3ed')
      P(d,[(14,18),(24,23),(24,35),(18,29)],'#2b609c')
      P(d,[(34,18),(30,29),(24,35),(24,23)],'#60b9d5')
      L(d,[(24,10),(34,18),(24,23),(14,18),(24,10)],'#b9f5ee')
      star(d,24,23,'#efffff',5);star(d,13,12,'#e1fff6',2)
    elif n==10:
      # ornate luminous reliquary, spiral healing thread with distinct bright ivory center.
      P(d,[(23,7),(26,10),(26,15),(32,15),(36,20),(32,24),(26,24),(26,33),(23,38),(20,33),(20,24),(13,24),(9,20),(13,15),(20,15),(20,10)],'#493c28')
      P(d,[(23,8),(25,11),(25,17),(31,17),(34,20),(31,22),(25,22),(25,33),(23,36),(21,33),(21,22),(14,22),(11,20),(14,17),(21,17),(21,11)],'#e4b85e')
      L(d,[(23,11),(23,19),(15,19)],'#fff7cf',2);L(d,[(23,21),(23,32),(24,29)],'#fff7cf',2)
      ellipse_arc(d,(6,13,41,37),10,190,'#4ba96e',4);ellipse_arc(d,(6,13,41,37),10,190,'#c9ef9c',2)
      ellipse_arc(d,(11,9,40,32),185,360,'#a7e18a',2)
      star(d,9,23,'#f6efab',2);star(d,37,13,'#edffc3',3);star(d,35,33,'#f6efab',1)
    elif n==11:
      crystal(d,25,21,10,17);crystal(d,15,29,7,11);crystal(d,35,30,6,10)
      link(d,12,19,-.7);link(d,19,25,.75);link(d,27,31,-.5);link(d,35,35,.6)
      star(d,25,7,'#e2fff7',2);star(d,37,15,'#e2fff7',2)
    elif n==12: # covering shield plus allied silhouette
      shield(d,(18,24),-.15)
      E(d,35,13,4,5,'#c7e9ef')
      P(d,[(29,31),(29,21),(35,18),(41,21),(41,31),(37,36),(32,36)],'#8caab3')
      L(d,[(28,30),(35,35),(43,29)],'#dcefe9',2);star(d,36,11,WHITE,2)
    elif n==13: # incoming strike misses the ghosted footprint
      E(d,29,11,4,4,'#e6f5c2')
      P(d,[(24,16),(30,15),(34,25),(37,34),(32,36),(28,26),(18,33),(15,29)],'#9bd486')
      for y in (17,24,31):L(d,[(6,y),(19,y-4)],'#85dca0',2)
      arrow(d,7,40,37,8);star(d,37,8,WHITE,2)
    elif n==14: # cleanse, broken shackle around an ivory light
      ellipse_arc(d,(6,6,42,42),0,359,'#8bd6a4',2)
      link(d,12,22,-.8);link(d,35,27,.7)
      P(d,[(23,7),(26,19),(38,23),(26,27),(23,40),(20,27),(8,23),(20,19)],'#fff0bd')
      star(d,23,23,'#ffffff',5);star(d,36,12,'#b9f4d0',3)
    elif n==15:
      slash(d,[(5,32),(6,19),(15,10),(35,5),(44,12),(30,10),(15,17),(11,27)],'#b34d33','#f39b50','#ffdfa0')
      sword(d,(16,32),-math.pi/3);star(d,36,8,WHITE,3)
    elif n==16:
      sword(d,(17,30),-.95)
      for x,y in [(11,22),(23,34),(35,23)]:
        P(d,[(x,y-6),(x+3,y),(x+2,y+5),(x-2,y+5),(x-3,y)],'#e16170')
      L(d,[(8,35),(24,23),(41,5)],'#f8c0bb',2)
    elif n==17:
      shield(d,(30,19),.2,'red')
      sword(d,(12,33),-.55)
      L(d,[(28,10),(24,22),(33,22),(28,35)],'#fff0bc',3);star(d,28,21,WHITE,4)
    elif n==18:
      for r,col in ((19,'#9b4129'),(14,'#dc7846'),(9,'#ffb972')):
        ellipse_arc(d,(24-r,24-r,24+r,24+r),20,330,col,2)
      sword(d,(20,29),-math.pi/2);star(d,24,9,'#fff4c4',5)
    elif n==19:
      sword(d,(14,30),-.75);sword(d,(32,30),-2.4)
      star(d,24,20,'#fff5ce',5);star(d,34,10,'#ffd7a4',2)
    return a
def main():
    out=ROOT/'game/art/combat';out.mkdir(parents=True,exist_ok=True)
    atlas=Image.new('RGBA',(240,192));ids=[]
    renders=[[0,1,2,3,12],[4,5,6,7,13],[8,9,10,11,14],[15,16,17,18,19]]
    for row,entries in enumerate(renders):
      for col,n in enumerate(entries):
        i=render(n);assert i.size==(48,48) and i.getchannel('A').getextrema()==(0,255)
        atlas.paste(i,(col*N,row*N));ids.append((row+1)*100+col+1)
    atlas.save(out/'abilities.png',optimize=True)
    (out/'abilities.json').write_text(json.dumps({'cell':[N,N],'columns':5,'ids':ids,'art':'original pixel art','filter':'nearest'},indent=2)+'\n')
    # Export an enlarged review sheet only when invoked manually elsewhere.
    print('20 ORIGINAL ability icons; stable native IDs',ids)
if __name__=='__main__':main()
