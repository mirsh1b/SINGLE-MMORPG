"""Small cartographic pictograms, separate from walkable scene art."""
from pathlib import Path
import json
from pixel_canvas import *

W=40;H=40
D='#414c46'
STONE=('#37434d','#6d7980','#abb5af','#d0d0b6','#f0ead4')
BLUE=('#284459','#4c8db2','#86bbce')
RED=('#543133','#aa5747','#e39970')
GOLD=('#62513a','#c4a26b','#efcf83')


def shade(d,x,y,w,h=4):
    ellipse(d,(x,y,x+w-1,y+h-1),'#27392e44')


def peak(d,x0,y0,base,height,w,snow=True):
    peak_x=x0+w//2;py=base-height
    p=STONE if snow else ('#3e4c4e','#68756d','#88917d','#abae86','#d1d1ac')
    poly(d,[(x0,base),(peak_x,py),(x0+w-1,base)],p[0])
    poly(d,[(x0+2,base-1),(peak_x,py+2),(peak_x-1,base-1)],p[2]);poly(d,[(peak_x,py+2),(x0+w-3,base-1),(peak_x-1,base-1)],p[1])
    if snow:
        t=py+height//3; l=peak_x-w//6;r=peak_x+w//6
        poly(d,[(peak_x,py+1),(l,t),(l+2,t-1),(l+3,t+2),(peak_x,t-1),(peak_x+3,t+3),(r,t),(peak_x+1,py+3)],p[4])
        poly(d,[(peak_x,py+2),(peak_x,t-1),(peak_x+3,t+3),(r,t)],p[3])
    else:line(d,[(peak_x,py+3),(peak_x-4,base-3)],p[3])
    line(d,[(x0+2,base-2),(x0+5,base-2)],p[1])


def mountains(snow=True):
    im=canvas(W,H);d=draw(im);shade(d,2,31,37,5)
    peak(d,2,9,29,21,17,snow);peak(d,23,10,31,19,15,snow);peak(d,9,1,34,30,23,snow);return im


def tree(d,x,y,h,cool=False):
    a,b,c=(('#1c4c49','#367563','#87ae78') if cool else ('#274a35','#568d45','#b0c86c'))
    rect(d,x-1,y-4,x+1,y,'#634934')
    for top,w,base in ((y-h+7,10,y-2),(y-h+3,8,y-7),(y-h,6,y-11)):
        poly(d,[(x,top),(x-w//2,base),(x+w//2,base)],a)
        poly(d,[(x-1,top+3),(x-w//2+2,base-1),(x+1,base-1)],b);rect(d,x-1,top+3,x,top+4,c)


def woods(cool=False):
    im=canvas(W,H);d=draw(im);shade(d,3,33,34,5)
    for x,y,h in ((11,25,22),(25,23,21),(32,30,19),(8,34,19),(19,35,26)):tree(d,x,y,h,cool)
    return im


def mesa():
    im=canvas(W,H);d=draw(im);shade(d,3,33,34,5)
    for x,base,w,h in ((3,31,17,18),(22,29,15,20),(11,34,21,27)):
        y=base-h; poly(d,[(x,base),(x+4,y+2),(x+6,y),(x+w-6,y),(x+w-3,y+3),(x+w-1,base)],'#674e3d')
        poly(d,[(x+2,base-1),(x+5,y+4),(x+w-5,y+4),(x+w-5,base-1)],'#b67d50')
        poly(d,[(x+5,y+3),(x+7,y+1),(x+w-6,y+1),(x+w-4,y+3),(x+w-7,y+6),(x+7,y+6)],'#e4b26e')
        for q in (7,11,15):line(d,[(x+2,y+q),(x+w-5,y+q),(x+w-2,y+q+1)],'#9b6647')
    return im


def volcano():
    im=canvas(W,H);d=draw(im);shade(d,2,33,36,5)
    poly(d,[(2,34),(12,17),(14,12),(25,12),(27,17),(38,34)],'#3b3234')
    poly(d,[(5,33),(15,15),(21,15),(19,33)],'#71625c');poly(d,[(20,15),(25,15),(35,33),(19,33)],'#4c4442')
    ellipse(d,(14,9,26,15),'#78392e');ellipse(d,(16,10,24,13),'#f18b49')
    line(d,[(22,13),(23,19),(20,23),(24,26),(24,32),(28,33)],'#c94e32',3)
    line(d,[(22,13),(23,19),(20,23),(24,26),(24,32)],'#f5a049')
    poly(d,[(16,9),(14,5),(18,1),(20,6),(23,4),(24,9)],'#d36d31');poly(d,[(18,9),(17,5),(19,3),(20,8),(22,6),(22,9)],'#ffd77b')
    return im


def block(d,x,y,w,h):
    p=STONE
    rect(d,x,y,x+w-1,y+h-1,p[0]);rect(d,x+1,y+1,x+w-2,y+h-2,p[2]);rect(d,x+w-3,y+1,x+w-2,y+h-2,p[1]);line(d,[(x+1,y+1),(x+w-3,y+1)],p[4])
    for yy in range(y+5,y+h-2,4):line(d,[(x+1,yy),(x+w-2,yy)],p[1])
    for tx in range(x+2,x+w-3,4):rect(d,tx,y-2,tx+2,y,p[0]);rect(d,tx+1,y-1,tx+1,y,p[3])


def roof(d,x,y,w,p):
    poly(d,[(x,y+w//2),(x+w//2,y),(x+w-1,y+w//2),(x+w-1,y+w//2+2),(x,y+w//2+2)],p[0])
    poly(d,[(x+1,y+w//2),(x+w//2,y+1),(x+w//2,y+w//2)],p[2]);poly(d,[(x+w//2,y+1),(x+w-2,y+w//2),(x+w//2,y+w//2)],p[1])


def castle(p=BLUE):
    im=canvas(W,H);d=draw(im);shade(d,1,33,38,5)
    block(d,12,8,16,25);roof(d,11,1,18,p);block(d,3,18,11,16);roof(d,2,9,13,p);block(d,26,18,11,16);roof(d,25,9,13,p)
    block(d,11,23,18,12);rect(d,17,29,22,34,'#533d32');rect(d,18,27,21,29,'#533d32');rect(d,18,31,19,33,'#bb9061')
    for x,y in ((7,26),(29,26)):rect(d,x,y,x+2,y+5,p[1]);rect(d,x+1,y+1,x+1,y+3,p[2])
    rect(d,19,1,19,7,STONE[0]);poly(d,[(20,1),(26,2),(20,5)],p[2]);return im


def village():
    im=canvas(W,H);d=draw(im);shade(d,3,31,34,5)
    for x,y,w,p in ((3,17,12,RED),(24,16,12,BLUE),(15,22,11,GOLD)):
        rect(d,x+1,y,x+w-2,y+11,'#645444');rect(d,x+2,y+1,x+w-3,y+10,'#d7c3a0');roof(d,x,y-w//2,w,p);rect(d,x+w//2,y+6,x+w//2+2,y+10,'#805b3b')
    return im


def cave():
    im=canvas(W,H);d=draw(im);shade(d,1,33,38,5);p=STONE
    poly(d,[(3,33),(5,23),(11,11),(18,6),(26,9),(33,16),(37,33)],p[0])
    poly(d,[(5,31),(8,22),(14,11),(18,8),(22,11),(15,22),(14,31)],p[2]);poly(d,[(22,10),(28,12),(33,23),(35,31),(26,31),(25,20)],p[1])
    poly(d,[(14,32),(14,23),(18,18),(22,18),(26,23),(26,32)],'#332b38');line(d,[(15,31),(16,25),(19,20),(21,20),(25,25)],'#986ea2')
    return im


def bridge():
    im=canvas(W,H);d=draw(im)
    rect(d,2,16,37,28,'#42514f');rect(d,3,17,36,26,'#aa7846')
    for x in range(4,36,4):line(d,[(x,17),(x,26)],'#644b39');line(d,[(x+1,18),(x+1,25)],'#d3a268')
    for x in (4,16,24,34):rect(d,x-1,13,x+1,30,STONE[1]);rect(d,x-2,12,x+2,15,STONE[3])
    line(d,[(3,16),(36,16)],'#d6b78a');line(d,[(3,28),(36,28)],'#93694a')
    return im


def atlas(out,meta):
    e=[('snow_peaks',mountains()),('rock_peaks',mountains(False)),('green_forest',woods()),('boreal_forest',woods(True)),
       ('sand_mesa',mesa()),('volcano',volcano()),('city_blue',castle()),('city_red',castle(RED)),
       ('city_gold',castle(GOLD)),('village',village()),('cave',cave()),('crossing',bridge())]
    im=canvas(6*W,2*H);data={}
    for i,(tag,a) in enumerate(e):
        x=(i%6)*W;y=(i//6)*H;im.paste(a,(x,y));data[tag]=[x,y,W,H]
    svg(im,out)
    if meta:Path(meta).write_text(json.dumps({'texture':'res://art/cartography.svg','region_origin':'top_left','center':[20,20],'icons':data},indent=2)+'\n')
    return im

if __name__=='__main__':
    root=Path(__file__).resolve().parents[1]
    atlas(root/'game/art/cartography.svg',root/'game/art/cartography.json')
