"""Original 48x64 tree and undergrowth atlas, consistent 2D light from upper left."""
from pathlib import Path
from random import Random
import json
from pixel_canvas import *

W,H=48,64
A=(24,56)
BARK=('#49372e','#76503a','#a27145','#c69b58')
PINE=('#153f39','#24604e','#38785b','#63a56b','#a0c77b')
CEDAR=('#183d44','#25545b','#367565','#4d9880','#81b6a1')
OAK=('#2b4a36','#426f41','#5b9544','#84b650','#bdd272')
BIRCH=('#344e32','#658042','#92ae48','#bec85f','#e3df9b')
GOLD=('#594334','#935d35','#c58b3e','#e7b856','#f0d978')
BLOSSOM=('#5e424c','#985b70','#c97c87','#e6a3a6','#f4c9bd')
SCRUB=('#3f5038','#5a7040','#8c974e','#b1b967','#d7d184')


def foot_shadow(d,wide=18):
    ellipse(d,(24-wide,49,24+wide-1,59),'#243a3760')
    ellipse(d,(24-wide+4,51,24+wide-3,57),'#263a3464')


def trunk(d,height=30,birch=False,width=5,seed=1):
    r=Random(seed);p=BARK if not birch else ('#615e51','#9a9b83','#d6d4ad','#efe3bc')
    x=24-width//2
    poly(d,[(x-3,55),(x,51),(x,55-height),(x+width-1,55-height-2),(x+width-1,50),(x+width+4,55),(x+width+1,56),(x-1,56)],p[0])
    rect(d,x+1,56-height,x+width-2,54,p[1]);line(d,[(x+1,57-height),(x+1,54),(x-1,55)],p[2])
    for y in range(55-height+1,54,4):
        k=x+r.randrange(1,width-1);rect(d,k,y,k+1,y+1,p[0] if birch else p[2])
    if birch:
        for y in range(58-height,54,5):line(d,[(x+1,y),(x+width-3,y)],p[0])
        line(d,[(x+2,57-height),(x+2,53)],p[3])


def layered_bough(d,cx,top,w,h,p,rng):
    # Sawtooth silhouette with drooping ends and a lit cone on the left.
    bottom=top+h;half=w//2;left=cx-half;right=cx+half-1
    pts=[(cx,top),(cx-3,top+5),(cx-4,top+4),(cx-7,top+9),(left+5,bottom-9),
         (left+3,bottom-9),(left+4,bottom-6),(left,bottom-3),(left+2,bottom),(left+7,bottom-2),
         (left+9,bottom),(cx-2,bottom-3),(cx+2,bottom-1),(right-8,bottom-3),(right-5,bottom-1),
         (right,bottom-3),(right-3,bottom-8),(right-6,bottom-8),(cx+5,top+6),(cx+3,top+6)]
    poly(d,pts,p[0]);poly(d,[(cx,top+2),(left+2,bottom-3),(left+8,bottom-4),(left+12,bottom-3),(cx-1,bottom-5),(cx+5,bottom-4),(right-3,bottom-4),(right-6,bottom-8)],p[1])
    poly(d,[(cx-1,top+3),(left+5,bottom-5),(left+8,bottom-7),(cx-2,bottom-7),(cx+2,bottom-10),(cx,top+6)],p[2])
    # Thin angular branch tips; spacing and dark roots break up repeated triangular planes.
    for y in range(top+7,bottom-3,4):
        half_at=int((y-top)/(max(1,h))*half)
        for x in range(cx-half_at+2,cx+half_at-1,4):
            q=rng.randrange(5)
            if q>=2:
                line(d,[(x,y),(x-1,y+2),(x+2,y+2)],p[3] if x<=cx else p[2])
                if q==4 and x<cx:rect(d,x-1,y-1,x,y,p[4])
            else:line(d,[(x,y+1),(x+2,y+2)],p[0])
    line(d,[(cx,top+2),(cx-3,top+7)],p[4])


def pine(p=PINE,short=False,seed=24):
    im=canvas(W,H);d=draw(im);r=Random(seed)
    foot_shadow(d,19 if not short else 15);trunk(d,28,width=5,seed=seed)
    if short:
        layers=[(27,30,20),(19,26,19),(10,22,18)]
    else:
        layers=[(25,41,26),(16,35,25),(8,29,25),(1,20,22)]
    for i,(top,w,h) in enumerate(layers):
        layered_bough(d,24+(i%2),top,w,h,p,r)
    # A couple of actual cone groups deepen the bottom crown without covering feet.
    if not short:
        for x,y in ((12,45),(34,43)):
            rect(d,x,y,x+1,y+2,'#825840');rect(d,x,y,x,y,'#b38352')
    return im


def clump(d,cx,cy,rx,ry,p,rng):
    """Irregular lobes, all interior pixel highlights constrained to silhouette."""
    tmp=canvas(W,H);td=draw(tmp);mask=canvas(W,H);md=draw(mask)
    lobes=[(0,0,rx,ry),(-rx//2,-ry//3,max(3,rx//2),max(3,ry//2)),(rx//3,-ry//2,max(3,rx//2),max(3,ry//2)),(rx//3,ry//3,max(3,rx//2),max(3,ry//2)),(-rx//2,ry//3,max(3,rx//2),max(3,ry//2))]
    for ox,oy,a,b in lobes:ellipse(md,(cx+ox-a,cy+oy-b,cx+ox+a,cy+oy+b),'white')
    rect(td,0,0,W-1,H-1,p[0])
    for ox,oy,a,b in lobes:
        if a>2 and b>2:ellipse(td,(cx+ox-a+1,cy+oy-b+1,cx+ox+a-1,cy+oy+b-1),p[1])
    for i in range(rx*ry//8):
        x=rng.randint(max(0,cx-rx-1),min(W-3,cx+rx));y=rng.randint(max(0,cy-ry-1),min(H-3,cy+ry))
        if mask.getpixel((x,y))[3] and not mask.getpixel((max(0,x-2),y))[3]:
            rect(md,x-1,y,x+1,y+1,'white');rect(td,x-1,y,x+1,y,p[1])
    for i in range(rx*ry//2):
        x=rng.randint(max(0,cx-rx),min(W-3,cx+rx));y=rng.randint(max(0,cy-ry),min(H-3,cy+ry))
        if mask.getpixel((x,y))[3] and ((x-cx)/max(1,rx))**2+((y-cy)/max(1,ry))**2<0.92:
            lit=(x+2*y <= cx+2*cy+ry//3);p0=p[2] if lit else p[1];p1=p[3] if lit else p[2]
            poly(td,[(x,y+1),(x+1,y),(x+3,y),(x+3,y+1),(x+2,y+1),(x+2,y+2),(x,y+2)],p0)
            if rng.randrange(3)!=0:line(td,[(x+1,y),(x+2,y)],p1)
            if lit and rng.randrange(5)==0:rect(td,x+1,y,x+1,y,p[4])
    d._image.paste(tmp,(0,0),mask.getchannel('A'))


def deciduous(p=OAK,kind=0,seed=17):
    im=canvas(W,H);d=draw(im);r=Random(seed)
    foot_shadow(d,20);trunk(d,42,birch=kind==1,width=6 if kind==0 else 4,seed=seed)
    d.line([(24,45),(13,28),(8,25)],fill=BARK[0],width=3);d.line([(24,43),(35,30)],fill=BARK[1],width=3)
    if kind==1:
        clusters=[(18,34,11,12),(30,31,11,12),(17,18,11,13),(29,17,11,13),(24,10,9,10)]
    elif kind==2:
        clusters=[(10,31,9,11),(34,32,12,11),(24,42,12,9),(24,27,17,14),(11,18,10,9),(34,15,12,11),(22,12,13,10)]
    else:
        clusters=[(12,33,11,11),(33,33,12,11),(23,39,13,10),(24,25,17,15),(10,18,11,10),(34,16,11,11),(22,12,14,11)]
    for x,y,a,b in clusters:clump(d,x,y,a,b,p,r)
    # Small broken highlights leaf dust; not isolated flying pixels.
    for x,y in ((8,19),(16,9),(27,13),(34,20),(17,29),(25,23)):
        if im.getpixel((x,y))[3]:rect(d,x,y,x+1,y,p[4])
    return im


def shrub(p=OAK,flower=False,seed=33):
    im=canvas(W,H);d=draw(im);r=Random(seed)
    foot_shadow(d,17)
    for x,y,a,b in ((12,46,8,7),(33,46,9,8),(22,48,13,7),(24,42,10,8)):
        clump(d,x,y,a,b,p,r)
    if flower:
        for x,y in ((11,43),(15,47),(21,39),(26,45),(30,40),(35,46)):
            if not im.getpixel((x,y))[3]:continue
            co=r.choice(('#f7d8ab','#efa0af','#f3de75'))
            line(d,[(x-1,y),(x+1,y)],co);line(d,[(x,y-1),(x,y+1)],co);rect(d,x,y,x,y,'#b76d42')
    return im


def flowers(seed=42):
    im=canvas(W,H);d=draw(im);r=Random(seed)
    for i in range(11):
        x=r.randrange(9,39);y=r.randrange(43,55)
        line(d,[(x,y),(x,y-4)],'#3b784d');line(d,[(x-2,y-2),(x,y),(x+2,y-3)],'#79b45e')
        c=r.choice(('#eee2b8','#efc45d','#d896b9','#dce9d5'))
        line(d,[(x-1,y-4),(x+1,y-4)],c);line(d,[(x,y-5),(x,y-3)],c);rect(d,x,y-4,x,y-4,'#e1ac55')
    return im


def make_atlas(out,manifest=None):
    e=[('pine_tall',1,pine()),('pine_blue',1,pine(CEDAR,False,28)),('pine_young',1,pine(PINE,True,18)),
       ('oak',1,deciduous()),('birch',1,deciduous(BIRCH,1,23)),('maple',1,deciduous(GOLD,2,43)),
       ('blossom',1,deciduous(BLOSSOM,0,47)),('shrub',0,shrub()),('flowering_shrub',0,shrub(OAK,True,36)),
       ('dry_shrub',0,shrub(SCRUB,False,58)),('flower_patch',0,flowers())]
    atlas=canvas(W*6,H*2);data={}
    for i,(n,solid,im) in enumerate(e):
        x=(i%6)*W;y=(i//6)*H;atlas.paste(im,(x,y));data[n]={'region':[x,y,W,H],'anchor':list(A),'footprint':[1,1] if solid else [0,0]}
    svg(atlas,out)
    if manifest: Path(manifest).write_text(json.dumps({'texture':'res://art/vegetation.svg','scale':2,'anchor_convention':'south_edge_center','sprites':data},indent=2)+'\n')
    return atlas

if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    make_atlas(root/'game/art/vegetation.svg',root/'game/art/vegetation.json')
