"""Original 1:2 pixel art: stone audience hall, blue brocade, brass cartography."""
from pathlib import Path
import random, math
from PIL import Image,ImageDraw
out=Path('game/art/facilities');out.mkdir(parents=True,exist_ok=True)
rnd=random.Random(2743)
im=Image.new('RGBA',(512,352),'#444a4a');d=ImageDraw.Draw(im)
def rect(box,c):d.rectangle(box,fill=c)
def poly(a,c):d.polygon(a,fill=c)
def line(a,c,n=1):d.line(a,fill=c,width=n)
def diamond(x,y,r,c):poly([(x-r,y),(x,y-r),(x+r,y),(x,y+r)],c)
for y in range(0,352,8):
    for x in range(-10 if y%16 else 0,512,19):
        fill=rnd.choice(['#889190','#8f9692','#969989','#92998d','#83918e'])
        rect((x,y,x+17,y+6),fill)
        line([(x+2,y),(x+15,y)],'#a5aca1')
        if rnd.randrange(5)==0:line([(x+6,y+3),(x+9,y+3),(x+11,y+4)],'#7e8780')
# Malachite and bronze floor borders, runner with chain inlay.
for at in [17,21,26]:
    d.rectangle((at,at,511-at,351-at),outline=['#4b726d','#d5b771','#597a76'][[17,21,26].index(at)],width=2)
rect((208,38,303,351),'#735744');rect((211,38,300,351),'#b99a5c')
rect((214,38,297,351),'#234c61');rect((221,38,290,351),'#31556c')
for y in range(42,344,16):
    for x in [217,294]:
        diamond(x,y,2,'#d7bd77')
    for x in [225,286]:line([(x,y),(x+1,y+1)],'#507281')
# Central circular seal is recessed mosaic, not a blocking furnishing.
for r,c in [(46,'#746858'),(43,'#e1c383'),(40,'#324d52'),(36,'#aa955f'),(33,'#365861')]:
    d.ellipse((256-r,178-r,256+r,178+r),fill=c)
for i in range(16):
    a=math.pi*2*i/16;x=256+int(37*math.cos(a));y=178+int(37*math.sin(a))
    diamond(x,y,1,'#e4cb93')
for i in range(8):
    a=math.pi*i/4;b=a+math.pi/2
    tip=(256+int((30 if i%2==0 else 21)*math.cos(a)),178+int((30 if i%2==0 else 21)*math.sin(a)))
    left=(256+int(6*math.cos(b)),178+int(6*math.sin(b)))
    right=(256-int(6*math.cos(b)),178-int(6*math.sin(b)))
    poly([(256,178),tip,left],'#e8cb85');poly([(256,178),tip,right],'#927d4c')
diamond(256,178,4,'#c26951')
# Stone crenellations, warm south threshold gap and inward bevels.
for west,east,y,h in [(0,511,0,22),(0,239,331,21),(272,511,331,21)]:
    rect((west,y,east,y+h-1),'#384b4d')
    for j in range(0,h,6):
        for x in range(west-(9 if j%12 else 0),east+1,19):
            l=max(x,west);r=min(x+17,east)
            if l>=r:continue
            rect((l,y+j,r,min(y+j+4,y+h-1)),rnd.choice(['#808983','#75817e','#8b8c81']))
            line([(l,y+j),(r,y+j)],'#acac95')
for x in [0,495]:
    for y in range(20,332,12):
        rect((x,y,x+16,y+10),'#515f5b')
        rect((x+1,y,x+13,y+8),rnd.choice(['#859087','#899389','#788881']))
for x in [48,152,352,456]:
    rect((x-6,9,x+6,30),'#424d4b');rect((x-4,9,x+4,27),'#b5b39a')
    rect((x-11,4,x+11,10),'#c4b897');rect((x-8,25,x+8,30),'#9d967d')
for x in [92,413]:
    rect((x-15,6,x+15,9),'#bc9d61')
    poly([(x-12,9),(x+12,9),(x+12,32),(x,42),(x-12,32)],'#284e66')
    poly([(x-9,11),(x+8,11),(x+8,30),(x,37),(x-9,30)],'#376e89');diamond(x,24,5,'#e8c67b')
im.save(out/'citadel_floor.png',optimize=True)
im=Image.new('RGBA',(336,128));d=ImageDraw.Draw(im)
def shade(x,y,w):d.ellipse((x-w,y-5,x+w,y+2),fill='#26353365')
# bar slot = raised canopy throne; rest are separate depth-sorted pieces.
for i in range(6):
    X=(i%3)*112+56;Y=(i//3)*64+57
    shade(X,Y,34 if i in (0,5) else 19)
    if i==0:
        for j,c in enumerate(['#706e61','#a79c7c','#c7b58d']):rect((X-39+j*4,Y-5-j*3,X+39-j*4,Y-j*3),c)
        for x in [X-25,X+25]:
            rect((x-3,Y-43,x+3,Y-9),'#7a5a35');rect((x-2,Y-43,x,Y-10),'#dfbf79')
        poly([(X-30,Y-41),(X,Y-55),(X+30,Y-41),(X+28,Y-37),(X-28,Y-37)],'#526b74')
        line([(X-28,Y-42),(X,Y-54),(X+28,Y-42)],'#e5c27b',2)
        poly([(X-15,Y-10),(X-15,Y-33),(X-9,Y-32),(X,Y-41),(X+9,Y-32),(X+15,Y-33),(X+15,Y-10)],'#b19053')
        rect((X-10,Y-29,X+10,Y-12),'#315d77');diamond(X,Y-21,4,'#e6c77e')
        rect((X-14,Y-14,X+14,Y-9),'#bd9d63')
    elif i==1:
        rect((X-6,Y-19,X+6,Y-3),'#59686b');rect((X-11,Y-6,X+11,Y-1),'#a6a18b')
        poly([(X-13,Y-23),(X+13,Y-23),(X+7,Y-14),(X-7,Y-14)],'#9b784b')
        for dx,h,c in [(-7,10,'#da7346'),(2,18,'#e98b42'),(7,11,'#fac264'),(0,12,'#ffe184')]:
            poly([(X+dx-4,Y-24),(X+dx+2,Y-24-h),(X+dx+4,Y-24)],c)
    elif i==2:
        rect((X-21,Y-9,X-17,Y-1),'#493b2d');rect((X+17,Y-9,X+21,Y-1),'#493b2d')
        rect((X-24,Y-22,X+24,Y-8),'#b69960');rect((X-22,Y-20,X+22,Y-11),'#446a69')
        poly([(X-16,Y-16),(X-8,Y-19),(X-5,Y-15),(X+1,Y-17),(X+7,Y-13),(X-7,Y-13)],'#ccb991')
        for dx in [-16,13]:diamond(X+dx,Y-16,2,'#dc9c65')
    elif i==3:
        rect((X-4,Y-38,X+3,Y),'#655437');rect((X-15,Y-39,X+15,Y-36),'#c5aa70')
        poly([(X-12,Y-35),(X+12,Y-35),(X+12,Y-16),(X,Y-7),(X-12,Y-16)],'#375d72');diamond(X,Y-23,5,'#e2bb70')
    elif i==4:
        rect((X-13,Y-16,X+13,Y-2),'#736544');rect((X-13,Y-16,X+13,Y-12),'#af9458');rect((X-2,Y-12,X+2,Y-8),'#e6cc83')
    else:
        rect((X-27,Y-8,X-23,Y),'#584735');rect((X+23,Y-8,X+27,Y),'#584735')
        rect((X-30,Y-16,X+30,Y-6),'#8f794b');rect((X-29,Y-14,X+29,Y-9),'#355d73');line([(X-28,Y-14),(X+28,Y-14)],'#cfaf70')
im.save(out/'citadel_items.png',optimize=True)
