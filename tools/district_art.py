"""Original hand-authored pixel architecture, 96x112 frames. No external media."""
from pathlib import Path
from random import Random
import json
from pixel_canvas import *

CELL=(96,112)
ANCHOR=(48,104)
STONE=('#343b45','#525a61','#7f8986','#a4aaa2','#c6c7ad','#e1e2c6')
BLUE=('#243c61','#2c527c','#3d719e','#4e92bc','#82bdde')
RED=('#563331','#84433b','#bc624c','#e0805a','#f7a16d')
GREEN=('#284c4e','#386d60','#4a9380','#72b195','#9ccea5')
WOOD=('#352a29','#634438','#95633d','#b6824d','#d5aa64')


def shadow(d,box):
    # Alpha is painted per pixel; preserve the real terrain beneath the edge.
    ellipse(d,box,'#26363350')
    x,y,x1,y1=box
    ellipse(d,(x+3,y,x1-1,y1-2),'#26363368')


def wall(d,x,y,w,h,seed=12):
    rng=Random(seed); s=STONE
    rect(d,x,y,x+w-1,y+h-1,s[0]);rect(d,x+1,y+1,x+w-2,y+h-2,s[3])
    for r,ty in enumerate(range(y+2,y+h-2,5)):
        left=x+2-(r%2)*4
        while left<x+w-2:
            tw=rng.choice((7,8,9,10));l=max(x+1,left);end=min(x+w-2,left+tw-2);bot=min(y+h-2,ty+3)
            if end>=l:
                color=rng.choices([s[2],s[3],s[4]],[1,5,4])[0]
                rect(d,l,ty,end,bot,color);line(d,[(l,ty),(end,ty)],s[4] if color!=s[4] else s[5]);
                if bot>ty+1: line(d,[(l,bot),(end,bot)],s[2])
            left+=tw
    rect(d,x+w-3,y+1,x+w-2,y+h-2,s[1]);rect(d,x+1,y+1,x+1,y+h-2,s[4]);line(d,[(x,y+h-1),(x+w-1,y+h-1)],s[0])


def battlement(d,x,y,w,h=8):
    s=STONE
    rect(d,x,y+3,x+w-1,y+h-1,s[0]);rect(d,x+1,y+3,x+w-2,y+h-3,s[3]);line(d,[(x+1,y+3),(x+w-2,y+3)],s[5]);line(d,[(x+1,y+h-2),(x+w-2,y+h-2)],s[1])
    for tx in range(x+1,x+w-5,8):
        rect(d,tx,y,tx+5,y+5,s[0]);rect(d,tx+1,y+1,tx+4,y+4,s[4]);line(d,[(tx+1,y+1),(tx+4,y+1)],s[5]);line(d,[(tx+4,y+2),(tx+4,y+4)],s[2])


def roof(d,x,y,w,h,palette,seed=15):
    """Hipped tile roof: broad upper plane, vertical eaves, coherent 1px stepped shingles."""
    p=palette; rng=Random(seed); ridge_y=y+2; base=y+h-1; left=x+w//4; right=x+w-1-w//4
    outline=[(x,base-3),(left,ridge_y-1),(right,ridge_y-1),(x+w-1,base-3),(x+w-1,base),(x,base)]
    poly(d,outline,p[0]);mask=canvas(96,112);md=draw(mask)
    poly(md,[(x+1,base-3),(left,ridge_y),(right,ridge_y),(x+w-2,base-3)],'white')
    # Tile contours and every decorative pixel are clipped to the roof plane.
    lay=canvas(96,112);ld=draw(lay)
    poly(ld,[(x+1,base-3),(left,ridge_y),(right,ridge_y),(x+w-2,base-3)],p[2])
    poly(ld,[(right,ridge_y),(right-6,base-3),(x+w-2,base-3)],p[1])
    for k,ty in enumerate(range(y+3,base-2,4)):
        for tx in range(x+(k%2)*3,x+w,6):
            col=rng.choice([p[1],p[2],p[2],p[3]])
            rect(ld,tx,ty,tx+4,ty+2,col);line(ld,[(tx,ty),(tx+3,ty)],p[3] if tx<right else p[2]);line(ld,[(tx+4,ty+1),(tx+4,ty+2)],p[1])
        line(ld,[(x,ty+3),(x+w,ty+3)],p[0])
    im=d._image;im.paste(lay,(0,0),mask.getchannel('A'))
    line(d,[(x+2,base-4),(left,ridge_y),(right,ridge_y)],p[4]);line(d,[(right,ridge_y),(x+w-3,base-4)],p[2]);line(d,[(x+1,base-1),(x+w-2,base-1)],p[1]);line(d,[(left,ridge_y+1),(right,ridge_y+1)],p[3])


def arch(d,x,y,w,h,kind='door'):
    s=STONE if kind=='door' else WOOD
    left=x;right=x+w-1;b=y+h-1;cx=x+w//2
    poly(d,[(left,b),(left,y+5),(left+3,y+1),(cx,y),(right-3,y+1),(right,y+5),(right,b)],s[0])
    poly(d,[(left+1,b-1),(left+1,y+5),(left+4,y+2),(cx,y+1),(right-4,y+2),(right-1,y+5),(right-1,b-1)],s[3]);
    poly(d,[(left+3,b-1),(left+3,y+6),(left+5,y+4),(cx,y+3),(right-5,y+4),(right-3,y+6),(right-3,b-1)],'#3c2927')
    for k in range(left+4,right-3,3):line(d,[(k,y+7),(k,b-2)],'#8d5d3c');line(d,[(k+1,y+8),(k+1,b-2)],'#5a3b31')
    for ty in (y+8,b-6):line(d,[(left+3,ty),(right-3,ty)],'#342d2a');line(d,[(left+3,ty-1),(right-3,ty-1)],'#a37e51')
    rect(d,cx+1,b-8,cx+2,b-7,'#f8cb75')
    line(d,[(left,b-1),(right,b-1)],s[0]);line(d,[(left-1,b),(right+1,b)],s[2])


def window(d,x,y,w=8,h=12):
    s=STONE
    rect(d,x,y+3,x+w-1,y+h-1,s[1]);poly(d,[(x+1,y+4),(x+3,y),(x+w-4,y),(x+w-2,y+4),(x+w-2,y+h-2),(x+1,y+h-2)],s[5]);rect(d,x+2,y+4,x+w-3,y+h-3,'#334454');rect(d,x+3,y+5,x+w-4,y+h-4,'#82a5aa');line(d,[(x+w//2,y+4),(x+w//2,y+h-3)],'#4b645f');line(d,[(x+2,y+h//2),(x+w-3,y+h//2)],'#334454');line(d,[(x,y+h-1),(x+w-1,y+h-1)],s[0])


def banner(d,x,y,palette):
    rect(d,x-1,y-2,x+10,y-1,WOOD[0]);rect(d,x,y-2,x+9,y-2,WOOD[4]);
    poly(d,[(x,y),(x+9,y),(x+9,y+19),(x+5,y+23),(x,y+19)],palette[0]);poly(d,[(x+1,y+1),(x+8,y+1),(x+8,y+18),(x+5,y+21),(x+1,y+18)],palette[2]);line(d,[(x+1,y+1),(x+1,y+18)],palette[3]);
    poly(d,[(x+5,y+4),(x+7,y+8),(x+5,y+12),(x+3,y+8)],'#f3d9a1');line(d,[(x+3,y+14),(x+7,y+14)],'#f3d9a1');line(d,[(x+5,y+11),(x+5,y+17)],'#e4b274')


def lamp(d,x,y):
    rect(d,x-1,y+2,x+1,y+10,WOOD[0]);rect(d,x,y+2,x,y+8,WOOD[3]);poly(d,[(x-2,y+1),(x,y-2),(x+2,y+1),(x+1,y+4),(x-1,y+4)],'#a55836');rect(d,x-1,y,x+1,y+2,'#ffd66c');rect(d,x,y-1,x,y+1,'#fff2a1')


def tower(d,x,y,w,h,pal,seed):
    wall(d,x+1,y+20,w-2,h-20,seed)
    window(d,x+w//2-4,y+31,8,10);window(d,x+w//2-4,y+48,8,9)
    # Thick hip-roof tower, stone ledge below and tiny pennant.
    roof(d,x,y,w,23,pal,seed);rect(d,x+1,y+23,x+w-2,y+25,STONE[1]);line(d,[(x+1,y+23),(x+w-3,y+23)],STONE[4])
    rect(d,x+w//2,y-6,x+w//2,y+4,WOOD[0]);poly(d,[(x+w//2+1,y-6),(x+w//2+8,y-5),(x+w//2+1,y-2)],pal[3])


def castle(pal):
    im=canvas(*CELL);d=draw(im)
    shadow(d,(0,91,95,109));wall(d,16,42,64,59,48);battlement(d,15,37,66)
    wall(d,32,28,32,65,58);roof(d,29,5,38,28,pal,44);window(d,44,37,8,13);banner(d,34,53,pal);banner(d,52,53,pal)
    wall(d,7,60,82,42,36);battlement(d,6,56,84)
    tower(d,3,22,25,80,pal,17);tower(d,68,22,25,80,pal,18)
    banner(d,10,76,pal);banner(d,75,76,pal);arch(d,37,71,22,29);lamp(d,31,87);lamp(d,65,87)
    # Bottom step is inside the six-cell building footprint.
    for k in range(3): line(d,[(34-k,99+k),(61+k,99+k)],STONE[5-k])
    return im


def hall(pal,inn=False):
    im=canvas(*CELL);d=draw(im)
    shadow(d,(15,89,82,108));wall(d,19,45,58,56,31 if inn else 27)
    wall(d,26,34,44,46,19);roof(d,18,16,60,30,pal,20)
    if inn:
        rect(d,59,13,65,32,WOOD[0]);wall(d,60,13,5,16,21);rect(d,59,12,66,14,STONE[1]);line(d,[(60,12),(65,12)],STONE[4]);
        for x in (23,65): window(d,x,53,8,13)
        for x in (24,64):window(d,x,78,8,14)
        # Timber frame and little awning, sign is a cream leaf rather than copied icon.
        for x in (20,36,59,75):rect(d,x,47,x+1,100,WOOD[1]);
        line(d,[(20,66),(76,66)],WOOD[1],2);rect(d,35,78,60,81,WOOD[0]);poly(d,[(34,78),(39,70),(55,70),(61,78)],pal[2]);line(d,[(34,78),(61,78)],pal[4]);
        rect(d,64,67,72,76,WOOD[0]);rect(d,65,68,71,75,WOOD[3]);ellipse(d,(67,69,69,73),'#f4dda9')
    else:
        for x in (23,65):window(d,x,51,9,14);banner(d,x,73,pal)
        window(d,44,47,9,17);wall(d,34,62,28,39,48);roof(d,31,47,34,17,pal,57);banner(d,43,66,pal)
    arch(d,39,81,18,21,'timber' if inn else 'door');lamp(d,34,88);lamp(d,61,88)
    line(d,[(35,103),(60,103)],STONE[3]);return im


def stall(pal=RED):
    im=canvas(*CELL);d=draw(im);shadow(d,(20,90,77,107));
    for x in (24,69):rect(d,x,60,x+3,102,WOOD[0]);rect(d,x+1,61,x+1,101,WOOD[3])
    rect(d,25,87,72,100,WOOD[0]);rect(d,27,88,70,94,WOOD[3]);rect(d,28,95,69,99,WOOD[1]);
    for x in range(28,66,7):line(d,[(x,95),(x,99)],WOOD[3])
    for i,x in enumerate((30,40,50,60)):
        y=86;rect(d,x,y-3,x+8,y+2,WOOD[1]);rect(d,x+1,y-2,x+7,y+1,WOOD[2]);
        for dx,dy in ((2,0),(4,-2),(6,0)):
            co=('#d9764a','#e9bf49','#87b94f','#a45587')[i];ellipse(d,(x+dx-1,y+dy-1,x+dx+2,y+dy+1),co);rect(d,x+dx,y+dy-1,x+dx,y+dy-1,'#f5d875')
    poly(d,[(21,60),(30,48),(66,48),(75,60),(75,71),(21,71)],pal[0]);
    for i in range(6):
        l=22+i*9; c=pal[3] if i%2==0 else '#e9d4a6';a=30+i*6
        poly(d,[(a,50),(a+5,50),(l+8,61),(l+8,69),(l+1,69),(l,67),(l,61)],c);line(d,[(l,62),(l+8,62)],pal[1] if i%2==0 else '#b69378');
    return im


def fountain():
    im=canvas(*CELL);d=draw(im);shadow(d,(28,88,68,106));
    ellipse(d,(29,82,67,103),STONE[0]);ellipse(d,(30,78,65,99),STONE[1]);ellipse(d,(31,77,64,96),STONE[5]);ellipse(d,(34,80,61,93),'#216e89');ellipse(d,(36,81,59,91),'#43afc0');
    for x,y in ((35,86),(44,84),(55,88),(42,92),(58,83)):line(d,[(x,y),(x+3,y)],'#9fe9d2')
    rect(d,45,76,51,90,STONE[2]);ellipse(d,(42,73,54,80),STONE[4]);ellipse(d,(43,74,53,77),'#358ba8');rect(d,47,65,49,76,'#97e6e2');line(d,[(48,65),(45,64),(42,68),(41,72)],'#b9f1ea');line(d,[(48,65),(51,64),(54,68),(55,73)],'#7bd8e1');
    for x,y in ((42,72),(54,72),(49,63),(40,75),(56,74)):rect(d,x,y,x,y+1,'#d7f0e2')
    return im


def forge():
    im=hall(RED,True);d=draw(im);
    # Replace central doorway with a visibly lit stone furnace and wide open face.
    wall(d,33,76,30,26,49);poly(d,[(37,101),(37,87),(42,81),(54,81),(59,87),(59,101)],STONE[0]);poly(d,[(39,100),(39,88),(44,84),(52,84),(57,88),(57,100)],'#74352e');
    for k in range(5):
        x=41+k*3;poly(d,[(x,99),(x-1,93-k%2),(x+1,89-k),(x+3,95),(x+3,99)],'#e9773a');poly(d,[(x,98),(x+1,94-k%2),(x+2,98)],'#f6c65c')
    line(d,[(39,100),(57,100)],STONE[1]);return im


def make_atlas(out,manifest=None):
    entries=[('castle_blue',6,4,castle(BLUE)),('castle_rust',6,4,castle(RED)),('guild_hall',4,3,hall(BLUE)),('inn',4,3,hall(GREEN,True)),('market_red',3,2,stall(RED)),('market_blue',3,2,stall(BLUE)),('fountain',2,2,fountain()),('forge',4,3,forge())]
    atlas=canvas(CELL[0]*4,CELL[1]*2); data={}
    for i,(name,cols,rows,im) in enumerate(entries):
        x=(i%4)*CELL[0];y=(i//4)*CELL[1];atlas.paste(im,(x,y));data[name]={'region':[x,y,*CELL],'anchor':list(ANCHOR),'footprint':[cols,rows]}
    svg(atlas,out)
    if manifest: Path(manifest).write_text(json.dumps({'texture':'res://art/districts.svg','scale':2,'anchor_convention':'south_edge_center','sprites':data},indent=2)+'\n')
    return atlas

if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    make_atlas(root/'game/art/districts.svg',root/'game/art/districts.json')
