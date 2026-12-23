"""Landmarks and vegetation: 24×32 authored pixel silhouettes, consistent overhead light."""
from pixel_canvas import *
def pine(v):
    im=canvas(24,32);d=draw(im)
    ellipse(d,(3,26,22,30),"#384c396e")
    rect(d,10,20,13,28,"#654b37");rect(d,10,23,11,28,"#9d754b")
    outline="#203f39";dark="#315a4b";mid="#38745a";light="#5c9765";sun="#8db86c"
    if v==1: dark,mid,light,sun="#2d5651","#326c61","#4f8d72","#b4c8b3"
    for top,base,half in [(13,26,11),(7,21,9),(1,15,7)]:
        poly(d,[(12,top),(12-half,base-3),(12-half,base),(12,base-2),(12+half-1,base),(12+half-1,base-3)],outline)
        poly(d,[(12,top+2),(13-half,base-3),(12,base-2),(10,base-5),(12,top+5),(12+half-2,base-2),(12+half-2,base-4)],dark)
        poly(d,[(11,top+2),(13-half,base-3),(11,base-4),(13,base-8),(12,top+5)],mid)
        line(d,[(12,top+2),(10,top+5),(8,base-6),(5,base-4)],light)
        rect(d,11,top+2,11,top+3,sun)
    return im

def rock(v):
    im=canvas(24,32);d=draw(im)
    ellipse(d,(3,24,22,29),"#493b3660")
    top,mid,shade=("#b6b5a0","#858f8b","#596c70") if v==0 else ("#d7ad76","#a77e59","#715749")
    poly(d,[(3,23),(5,16),(10,12),(17,13),(22,18),(22,25),(16,28),(7,27)],"#3d4744")
    poly(d,[(4,22),(6,17),(12,13),(17,14),(20,18),(15,19),(11,23)],top)
    poly(d,[(4,23),(11,23),(15,19),(20,18),(21,24),(16,27),(7,26)],mid)
    poly(d,[(11,23),(15,19),(18,20),(16,27),(12,27)],shade)
    line(d,[(8,18),(11,16),(15,17)],"#ede0b0")
    return im

def house(v):
    im=canvas(24,32);d=draw(im)
    ellipse(d,(1,25,23,30),"#453f3268")
    wall="#d5bb8b";shade="#9e7b5c";outline="#4b3935"
    r0,r1,r2=("#295367","#407e90","#76a8a8") if v==0 else ("#7b4239","#ae6045","#dd8d62")
    rect(d,3,14,21,28,outline);rect(d,4,15,19,27,wall);rect(d,17,15,20,27,shade)
    for y in (17,22,26):line(d,[(4,y),(20,y)],"#b69b76")
    rect(d,4,17,8,21,outline);rect(d,5,18,7,20,"#7fbed0");line(d,[(6,18),(6,20)],"#dce5ce")
    rect(d,11,19,15,28,outline);rect(d,12,20,14,27,"#664837");rect(d,14,24,14,24,"#e0c378")
    poly(d,[(0,14),(10,3),(15,3),(23,14),(23,17),(1,17)],outline)
    poly(d,[(2,14),(11,4),(14,4),(21,14),(21,15),(2,15)],r0)
    poly(d,[(2,14),(11,4),(12,5),(12,14)],r1)
    for y in (9,12,15):line(d,[(max(2,11-(y-4)),y),(min(21,14+y-4),y)],r2)
    rect(d,17,4,19,11,outline);rect(d,18,4,18,9,"#bca188")
    return im

def wall(v):
    im=canvas(24,32);d=draw(im)
    rect(d,3,15,21,28,"#465b5c")
    rect(d,4,16,19,27,"#a3aea6");rect(d,17,16,20,27,"#758784")
    for y in (19,23,27):
        line(d,[(4,y),(20,y)],"#64716f")
        for x in range(6+(y%3),20,6):line(d,[(x,y-3),(x,y)],"#64716f")
    for x in (3,10,17):
        rect(d,x,11,x+4,16,"#465b5c");rect(d,x+1,12,x+3,15,"#d1d2b8")
    return im

def station(kind,v):
    im=canvas(24,32);d=draw(im)
    if kind==0: # harvest posts, mineral piles and baskets
        ellipse(d,(3,24,21,29),"#3b46385f")
        rect(d,4,18,18,26,"#644b35");rect(d,5,19,17,24,"#9e7947")
        for x in (5,10,15):rect(d,x,19,x,26,"#ca9b5b")
        for x,y in [(6,16),(11,13),(16,15)]:
            poly(d,[(x-3,y+3),(x,y-2),(x+4,y),(x+3,y+4)],"#516e58")
            poly(d,[(x-1,y),(x,y-2),(x+2,y)],"#b9cc77")
        line(d,[(3,26),(19,26)],"#4e3b2a")
    elif kind==1:
        im=house(v);d=draw(im)
        rect(d,18,16,22,23,"#554736");rect(d,19,17,21,22,"#d6b66e")
        rect(d,19,19,21,19,"#6b5540")
    else:
        ellipse(d,(0,24,23,30),"#473d3c7f")
        poly(d,[(1,26),(2,19),(6,11),(11,7),(18,10),(22,17),(23,26)],"#454650")
        poly(d,[(2,25),(4,18),(9,11),(13,9),(19,13),(21,22),(21,26)],"#8e8580")
        poly(d,[(7,26),(7,20),(10,16),(15,16),(18,20),(18,26)],"#312e43")
        rect(d,9,22,16,26,"#272d40")
        for x,y in [(4,19),(19,21)]:line(d,[(x,y+5),(x,y)],"#d4ae6e");rect(d,x-1,y-1,x+1,y,"#ffc971")
    return im

def prop_atlas():
    im=canvas(7*24,2*32)
    for v in range(2):
        for k,cell in enumerate((pine(v),rock(v),house(v),wall(v),station(0,v),station(1,v),station(2,v))):
            im.paste(cell,(k*24,v*32))
    return im
