"""Original 2D pixel-art tournament stage; physical x/y exactly native arena geometry.
No dynamic characters, fake crowds or collision data.
"""
from pathlib import Path
from PIL import Image,ImageDraw
import random,json,math
ROOT=Path(__file__).resolve().parents[2]
W,H=704,448; X,Y=160,80; C=16; RW,RH=384,288
im=Image.new("RGB",(W,H),"#233b35"); d=ImageDraw.Draw(im);rng=random.Random(2368)
def p(x,y):return (x+X,y+Y)
def rect(x,y,w,h,c):d.rectangle((x+X,y+Y,x+w-1+X,y+h-1+Y),fill=c)
def poly(pts,c):d.polygon([p(*a) for a in pts],fill=c)
def line(pts,c,w=1):d.line([p(*a) for a in pts],fill=c,width=w)
def ellipse(x,y,rx,ry,c,outline=None,w=1):d.ellipse((x-rx+X,y-ry+Y,x+rx+X,y+ry+Y),fill=c,outline=outline,width=w)
def dot(x,y,c):d.point(p(x,y),c)
def sandstone():
    # grassy courtyard beyond actual arena and curated stone walk.
    grass=['#344b38','#38513a','#3e573e','#405b3d','#36503b','#435b3f']
    for y in range(-80,368,4):
      for x in range(-160,544,4):rect(x,y,4,4,rng.choice(grass))
    for k in range(2600):
      x=rng.randrange(-160,544);y=rng.randrange(-80,368)
      dot(x,y,rng.choice(('#526c43','#293f34','#405b3a','#64804a')))
    # stone service walkway outside all walls
    rect(-92,-48,568,384,'#4e4b45')
    for y in range(-48,336,9):
      for x in range(-92-(y//9%2)*10,476,21):
       if x<-92:continue
       c=rng.choice(('#857865','#786e62','#8b806d','#877967','#746b5e'))
       rect(x,y,min(20,476-x),8,c);line([(x+1,y),(min(x+18,475),y)],'#998b76')
       if x+9<476 and rng.randrange(3)==0:line([(x+5,y+5),(x+8,y+7)],'#655d53')
    # ring floor, naturally textured compacted ochre sand, stone rim
    rect(0,0,RW,RH,'#5d5648');rect(16,16,352,256,'#b49565')
    for y in range(16,272,4):
      for x in range(16,368,4):
       v=math.sin(x*.038)*math.cos(y*.057)+rng.random()*.8
       c=('#bca171','#b79a6b','#b89c6d','#baa06e','#b29567','#b1996c')[min(5,max(0,int(2+v*2)))]
       rect(x,y,4,4,c)
    for k in range(7200):
      x=rng.randrange(18,366);y=rng.randrange(18,270)
      c=rng.choice(('#a88b60','#c4a878','#a68d67','#ceaf7b','#bb9d6d','#d5b783'))
      dot(x,y,c)
      if k%7==0:dot(x+1,y,c)
    # faint scuffs and sparse gravel clusters, not a distracting checkerboard
    for _ in range(100):
      x=rng.randrange(25,357);y=rng.randrange(24,266)
      line([(x,y),(x+2,y+1),(x+5,y+1)],'#ac936a')
    # doubled worn inset border within unobstructed field
    for off,c in [(20,'#947951'),(22,'#d7bb86'),(24,'#a58759')]:
      line([(off,off),(RW-1-off,off),(RW-1-off,RH-1-off),(off,RH-1-off),(off,off)],c)
    # subtle tournament medallion in stone/sand; symmetric, no fake mechanics
    for r,c in [(38,'#9b815b'),(36,'#d0b584'),(32,'#a98c65'),(29,'#c7ab7b')]:
      ellipse(192,144,r,r,None,c,1)
    for j in range(8):
      a=j*math.pi/4
      u=(math.cos(a),math.sin(a))
      line([(round(192+u[0]*29),round(144+u[1]*29)),(round(192+u[0]*38),round(144+u[1]*38))],'#987c57',2)
    # stamped small crossed swords
    for dx in [-1,1]:
      line([(192-12*dx,155),(192+12*dx,132)],'#a0835b',3)
      line([(192-12*dx,155),(192+12*dx,132)],'#d1b481')
      line([(192-15*dx,146),(192-6*dx,154)],'#987e57',2)
def brick(x,y,w,h,top=False):
    base=rng.choice(('#7c8280','#858886','#92918a','#80837d','#8a8b83'))
    rect(x,y,w,h,'#4a5050');rect(x+1,y+1,w-2,h-2,base)
    line([(x+2,y+1),(x+w-3,y+1)],'#b6b5a5')
    line([(x+w-2,y+2),(x+w-2,y+h-2)],'#666d6a')
    if h>4:line([(x+2,y+h-2),(x+w-3,y+h-2)],'#686d66')
    if w>=10 and rng.randrange(3)==0:line([(x+6,y+3),(x+7,y+4)],'#a5a59a')
def boundary():
    # Exact blocked perimeter cells. North wall and south lip; no impassable art in field.
    for y in (0,272):
     rect(0,y,384,16,'#3e4a4b')
     for x in range(0,384,16):
      brick(x,y,16,8);brick(x,y+8,16,8)
    for x in (0,368):
     for y in range(16,272,16):
      brick(x,y,16,16)
    # inner high stone coping and edge shadows all within blocked cells.
    rect(0,11,384,5,'#505b58');line([(2,11),(381,11)],'#d1c9ad',2)
    rect(0,272,384,5,'#b6b7a3');line([(2,276),(381,276)],'#636d68')
    line([(13,17),(13,270)],'#b9bbad',2);line([(370,17),(370,270)],'#787d72',2)
def crenellation(x,y,w,side):
    # external decorative curtain wall, behind field boundary.
    rect(x,y,w,15,'#515a57')
    for row in range(2):
      for k in range(0,w,12):brick(x+k,y+row*7,min(12,w-k),7)
    rect(x,y-2,w,3,'#c6c3ad')
    for k in range(2,w-5,16):
      rect(x+k,y-7,9,7,'#464d4b');rect(x+k+1,y-7,7,5,'#8e9288')
      line([(x+k+1,y-7),(x+k+7,y-7)],'#d2d0b9')
def banner(x,y,blue=True,w=14,h=26):
    shadow='#27352f'; color='#275d92' if blue else '#a34135';light='#438bbd' if blue else '#cf5944';edge='#e5c27e'
    rect(x-2,y-3,w+4,3,'#60482b');rect(x-2,y-3,w+4,1,'#e1bd7d')
    poly([(x+1,y+1),(x+w+2,y+1),(x+w+2,y+h+3),(x+w//2+2,y+h-1),(x+1,y+h+4)],shadow)
    poly([(x,y),(x+w,y),(x+w,y+h),(x+w//2,y+h-4),(x,y+h)],color)
    line([(x+1,y+1),(x+1,y+h-3),(x+w//2,y+h-6),(x+w-1,y+h-3),(x+w-1,y+1)],edge)
    rect(x+2,y+2,2,h-8,light);rect(x+w-4,y+2,2,h-8,'#264555' if blue else '#68332c')
    mid=x+w//2;cy=y+h//2-2
    P=[(mid-4,cy-5),(mid+5,cy+4)]
    line(P,'#f1d8a1',2);line([(mid+4,cy-5),(mid-5,cy+4)],'#f1d8a1',2)
    dot(mid,cy,'#fff0c8')
def post(x,y,blue):
    ellipse(x+1,y+4,5,3,'#323a33')
    rect(x-2,y-32,4,34,'#674d32');rect(x-1,y-31,1,32,'#c6a575')
    ellipse(x,y-34,3,3,'#d7ac67');dot(x-1,y-35,'#f7dda0')
    banner(x+2,y-28,blue,14,24)
def pillar(x,y,blue):
    # exact native obstruction 2×2 cells -> 32×32 px. No out-of-footprint opaque pixels.
    rect(x,y,32,32,'#5a5348')
    rect(x+1,y+22,30,9,'#575d58');rect(x+2,y+23,28,5,'#a0a397')
    rect(x+3,y+4,26,23,'#4b5657')
    for row in range(3):
      for j in range(2):brick(x+4+j*12,y+5+row*7,12,7)
    rect(x+3,y+2,26,8,'#b1b2a1');rect(x+5,y+4,22,4,'#757e78')
    rect(x+7,y+6,18,3,'#b6b8a7')
    rect(x+4,y+25,24,3,'#c1bba4')
    # small heraldic plaque on front face (no stand outside bounds).
    poly([(x+12,y+12),(x+20,y+12),(x+20,y+20),(x+16,y+24),(x+12,y+20)],'#ccb580')
    poly([(x+13,y+13),(x+19,y+13),(x+19,y+20),(x+16,y+22),(x+13,y+20)],'#286b9c' if blue else '#b54838')
    line([(x+14,y+16),(x+18,y+20)],'#f7e3ab');line([(x+18,y+16),(x+14,y+20)],'#f7e3ab')
def stand(x,y,w,blue):
    # sheltered empty timber spectator seats, entirely outside physical arena.
    rect(x-2,y-4,w+4,32,'#3c4033')
    for row in range(3):
      yy=y+row*8
      rect(x,yy,w,7,'#473924');rect(x+1,yy+1,w-2,4,'#ad8452');line([(x+2,yy+1),(x+w-3,yy+1)],'#ddba79')
      for z in range(x+6,x+w-2,15):line([(z,yy+1),(z,yy+4)],'#785735')
    for z in [x,x+w-4]:
      rect(z,y-7,4,36,'#614a32');rect(z+1,y-6,1,34,'#b89761')
    # striped awning covering only top half of stands; supporting ridge and scallops.
    red=('#356890','#73a3ba') if blue else ('#9b3d37','#d17252')
    for j in range(0,w,8):
     poly([(x+j,y-15),(x+min(j+8,w),y-15),(x+min(j+8,w),y-1),(x+j,y-1)],red[(j//8)%2])
     poly([(x+j,y-1),(x+min(j+8,w),y-1),(x+min(j+7,w),y+3),(x+j+1,y+3)],'#d5bc8b' if j//8%2 else red[0])
    line([(x+1,y-15),(x+w-1,y-15)],'#ead2a0',2)
    line([(x,y-1),(x+w-1,y-1)],'#5c4d3e')
    banner(x+w//2-6,y+5,blue,12,16)
def brazier(x,y):
    ellipse(x,y+6,7,4,'#383d33');rect(x-7,y+2,14,3,'#452e25')
    poly([(x-7,y-3),(x+7,y-3),(x+4,y+5),(x-4,y+5)],'#75523a')
    line([(x-7,y-3),(x+7,y-3)],'#c6a16c',2)
    poly([(x-5,y-3),(x-4,y-8),(x-1,y-6),(x+1,y-12),(x+4,y-5),(x+6,y-8),(x+6,y-3)],'#ed8137')
    poly([(x-2,y-3),(x,y-7),(x+2,y-5),(x+3,y-3)],'#ffe1a0')
    dot(x+3,y-12,'#ffc45c')
def bush(x,y):
    ellipse(x,y,9,5,'#304536');ellipse(x-3,y-3,6,6,'#426544');ellipse(x+3,y-4,5,5,'#537148')
    for v in [(x-4,y-6),(x+1,y-7),(x+5,y-2)]:dot(*v,'#78945c')
def tree(x,y,oak=False):
    ellipse(x+4,y+2,12,6,'#293c32');rect(x-2,y-14,4,19,'#775036');rect(x-1,y-12,1,16,'#a77648')
    if oak:
      for dx,dy,rx,ry,c in [(-6,-18,11,10,'#2c503b'),(5,-16,11,9,'#335c3c'),(0,-25,12,10,'#477043'),(-6,-25,8,7,'#5e854d'),(5,-27,6,6,'#75975a')]:
        ellipse(x+dx,y+dy,rx,ry,c)
    else:
      for j in range(3):
       yy=y-4-j*10;sz=12-j*2
       poly([(x,yy-22),(x+sz,yy),(x+4,yy-2),(x,yy+1),(x-4,yy-1),(x-sz,yy)],'#284838')
       poly([(x,yy-20),(x-9+j,yy-1),(x-2,yy-3),(x,yy-1)],'#4b7549')
       line([(x-2,yy-12),(x-6,yy-5)],'#659256')
    for _ in range(9):dot(x+rng.randrange(-7,8),y-rng.randrange(7,29),'#6b9153')
def barrel(x,y):
    ellipse(x,y+2,7,5,'#474735');rect(x-5,y-9,11,12,'#65432e');rect(x-4,y-7,9,8,'#b78048');ellipse(x,y-8,5,3,'#c7955a')
    line([(x-5,y-4),(x+5,y-4)],'#504a40',2);line([(x-5,y+1),(x+5,y+1)],'#504a40',2)
def main():
    sandstone()
    # airy spectator terraces/courtyard; art stays outside native field boundary.
    for x,b in [(18,True),(116,True),(210,False),(308,False)]:
      stand(x,-38,58,b);stand(x,316,58,b)
    crenellation(0,-8,RW,0);crenellation(0,288,RW,1)
    boundary()
    # towers/flags outside left/right, symmetric.
    for x,b in [(-14,True),(398,False)]:
      for y in [10,278]:
       rect(x-9,y-7,18,14,'#555d58')
       for j in range(2):brick(x-9+j*9,y-7,9,14)
       post(x,y,b)
      # outer staff tent and access supplies; no fake fighters or fake spectators.
      stand(x-22,124,44,b);brazier(x-8,104);brazier(x+8,171)
      barrel(x-10,187);barrel(x+4,191)
    for x in [-111,495]:
      for y in [-35,24,94,207,304]:bush(x+rng.randrange(-8,9),y)
    for y in [-53,345]:
      for x in [-55,42,150,240,345,430]:bush(x,y)
    for x,y,oak in [(-130,0,False),(-122,118,True),(-140,232,False),(-123,326,True),(509,6,True),(527,98,False),(506,218,True),(526,338,False)]:tree(x,y,oak)
    pillar(8*C,5*C,True);pillar(14*C,11*C,False)
    out=ROOT/'game/art/arena';out.mkdir(parents=True,exist_ok=True)
    im.save(out/'tournament_ring.png',optimize=True)
    (out/'tournament_ring.json').write_text(json.dumps({'size':[W,H],'draw_scale':2,'origin_px':[-320,-160],'physical_source_rect':[160,80,384,288],'cell_px':16,'solid_perimeter':True,'solid_footprints':[[8,5,2,2],[14,11,2,2]],'source':'original artwork'},indent=2)+'\n')
    print("Arena art exact footprint 24×18; pillars (8,5), (14,11), no actor props")
if __name__=="__main__":main()
