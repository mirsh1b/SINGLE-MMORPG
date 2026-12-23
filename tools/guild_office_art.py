"""Reproducible original pixel art for the civic guild office (26x20 fine
cells). Each floor pixel is half a game pixel cell scale: 16 px per tile.
Furniture slots follow the shared enum and pivot (56,58), draw scale 2.
"""
from pathlib import Path
from PIL import Image,ImageDraw
import random

R=random.Random(741)
ROOT=Path("game/art/facilities")
ROOT.mkdir(parents=True,exist_ok=True)
def box(d,x,y,w,h,c):
    if w>0 and h>0:d.rectangle((x,y,x+w-1,y+h-1),fill=c)
def poly(d,pts,c):d.polygon(pts,fill=c)
def grain(d,x,y,w,h,c="#7a563e",n=20):
    if w<5 or h<4:return
    for _ in range(n):
        xx=x+R.randrange(1,w-2);yy=y+R.randrange(1,h-1)
        box(d,xx,yy,min(R.randrange(1,4),x+w-xx-1),1,c)
def marble(d,x,y,w,h):
    box(d,x,y,w,h,"#565e57")
    for j in range(0,h,8):
        start=-5*(1 if j//8%2 else 0)
        while start<w:
            a=max(start,0);b=min(start+16,w)
            c=R.choice(["#929286","#aaa496","#b6ac98","#9da094","#a7a78e","#989b8b"])
            box(d,x+a,y+j,b-a-1,min(7,h-j),c)
            box(d,x+a,y+j,b-a-1,1,"#d1c7af")
            if b-a>4 and h-j>3:box(d,x+a+2,y+j+3,4,1,"#97958a")
            start+=16
def carpet(d,x,y,w,h):
    box(d,x-1,y-1,w+2,h+2,"#52564f")
    box(d,x,y,w,h,"#31545b");box(d,x+2,y+2,w-4,h-4,"#d2ac61")
    box(d,x+4,y+4,w-8,h-8,"#28505a");box(d,x+6,y+6,w-12,h-12,"#3d6871")
    for yy in range(y+13,y+h-10,15):
        for xx in range(x+12,x+w-10,14):
            poly(d,[(xx,yy-5),(xx+4,yy),(xx,yy+5),(xx-4,yy)],"#8aa4a0")
            poly(d,[(xx,yy-2),(xx+2,yy),(xx,yy+2),(xx-2,yy)],"#d2b576")
def wood(d,x,y,w,h):
    box(d,x,y,w,h,"#523a2d");box(d,x+1,y+1,w-2,h-2,"#986c46")
    box(d,x+1,y+1,w-2,1,"#cca36b")
    grain(d,x,y,w,h,n=max(6,w*h//65))
def floor():
    im=Image.new("RGBA",(416,320),"#484d49");d=ImageDraw.Draw(im)
    marble(d,16,16,384,288)
    # Rich blue-gold aisle and administrative wing mats.
    carpet(d,192,60,48,243)
    for x in [32,280]:
        carpet(d,x,105,101,63);carpet(d,x,187,101,65)
    # Exterior collision band with deep trim, capstones and oak supports.
    marble(d,0,0,416,16);marble(d,0,16,16,288);marble(d,400,16,16,288)
    marble(d,0,304,192,16);marble(d,224,304,192,16)
    box(d,16,8,384,8,"#59675e");box(d,16,8,384,2,"#b2b5a2")
    box(d,11,16,5,288,"#758477");box(d,400,16,5,288,"#758477")
    box(d,16,16,384,3,"#514f45");box(d,16,19,3,285,"#67675a");box(d,397,19,3,285,"#67675a")
    for x in [36,108,180,254,328,380]:
        box(d,x-1,0,23,13,"#394a48");box(d,x+1,2,19,8,"#bba46d")
        box(d,x+2,3,7,6,"#dcd0a0");box(d,x+12,3,7,6,"#f3d9a2")
        box(d,x+9,2,2,9,"#71674b");box(d,x-1,11,23,2,"#c0b59b")
    for x in [17,76,151,222,295,364]:
        marble(d,x,0,12,16)
        box(d,x+3,7,6,6,"#3e4b46");box(d,x+4,8,4,4,"#f5c773");box(d,x+5,9,2,2,"#fff0a8")
    # Open stone threshold with brass studs; local x12..13 remains walkable.
    for x in [192,208]:
        box(d,x,304,16,16,"#958f79")
        for y in [306,312,318]:box(d,x,y,16,1,"#e1cc9d")
        box(d,x+2,310,2,1,"#655c46");box(d,x+12,316,2,1,"#b69c64")
    box(d,189,302,3,18,"#777361");box(d,224,302,3,18,"#777361")
    im.save(ROOT/"guild_office_floor.png")
def shadow(d,x,y,w,h):
    poly(d,[(x+3,y),(x+w-3,y),(x+w,y+3),(x+w-3,y+h),(x+3,y+h),(x,y+3)],"#323a36a0")
def book(d,x,y,c):
    box(d,x,y,5,8,"#4f3e34");box(d,x+1,y+1,4,7,c)
    box(d,x+1,y+1,1,7,"#daaf6a");box(d,x+2,y+5,2,1,"#e4caa2")
def scroll(d,x,y):
    box(d,x,y+1,12,7,"#685745");box(d,x+1,y,10,7,"#d6c6a1")
    box(d,x+2,y+2,7,1,"#87765a");box(d,x+3,y+4,6,1,"#988567")
    box(d,x+8,y+5,3,3,"#a84c43")
def furniture():
    im=Image.new("RGBA",(336,128),(0,0,0,0));d=ImageDraw.Draw(im)
    # 0: wide 7-cell registry desk, crown moulding and paper ledgers.
    shadow(d,0,46,112,15);box(d,0,26,112,29,"#514839");box(d,0,24,112,8,"#9f8154")
    box(d,0,23,112,2,"#d0b482")
    for x in range(3,110,15):
        wood(d,x,34,min(13,111-x),19);box(d,x+2,38,min(9,108-x),10,"#6e5940");box(d,x+3,39,min(7,107-x),1,"#b99b62")
    for x in [6,32,63,93]:scroll(d,x,24)
    for x,c in [(15,"#456d75"),(25,"#b2594d"),(76,"#70825a"),(82,"#847049")]:book(d,x,17,c)
    # 1: hearth with carved stone frame and glowing embers.
    x=112+40;shadow(d,x,46,32,14);marble(d,x,12,32,43)
    box(d,x-3,34,38,4,"#c4b8a1");box(d,x-3,33,38,1,"#f0d7a6")
    box(d,x+7,38,18,18,"#372d2b")
    poly(d,[(x+8,54),(x+11,48),(x+14,51),(x+16,42),(x+19,50),(x+22,47),(x+24,55)],"#e37434")
    poly(d,[(x+13,54),(x+17,48),(x+19,53),(x+22,50),(x+23,55)],"#ffd16b")
    marble(d,x-1,55,34,3)
    # 2: consultation desk (2x2), curved shadow and ink/papers.
    x=224+40;shadow(d,x-2,43,36,17)
    wood(d,x+2,35,5,22);wood(d,x+25,35,5,22);wood(d,x,20,32,26)
    box(d,x+1,21,30,2,"#cdaa73")
    box(d,x+4,29,25,1,"#654b34");scroll(d,x+4,25);scroll(d,x+16,32)
    box(d,x+25,24,4,5,"#293e44");box(d,x+26,25,2,2,"#758b8d")
    # 3: registry archive shelves (narrow 32 px wide, tall 48).
    x=40;y=64;shadow(d,x,y+47,32,13);wood(d,x,y+5,32,52)
    for j in [9,24,39]:
        box(d,x+3,y+j,26,12,"#514638")
        for i,col in enumerate(["#456c75","#996044","#aa925b","#754d47"]):book(d,x+4+6*i,y+j+3,col)
        box(d,x+2,y+j+11,28,2,"#c3a16a")
    # 4: document chest, reserved prop slot.
    x=112+40;y=64;shadow(d,x,y+47,32,13);wood(d,x,y+25,32,31)
    box(d,x,y+25,32,4,"#b99666");box(d,x,y+35,32,3,"#51493d")
    box(d,x+14,y+35,4,5,"#dabb6b")
    # 5: long side bench (1x3). Its footprint is drawn narrow, no fake chair.
    x=224+48;y=64;shadow(d,x,y+42,16,17);wood(d,x,y+9,16,47)
    box(d,x+2,y+11,12,39,"#4a6970");box(d,x+3,y+12,10,2,"#88a4a0")
    for yy in [21,34,47]:box(d,x+2,y+yy,12,1,"#34515b")
    im.save(ROOT/"guild_office_items.png")
if __name__=="__main__":
    floor();furniture()
