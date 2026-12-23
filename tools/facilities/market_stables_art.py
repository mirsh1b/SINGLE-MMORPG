"""Reproducible, original 16px/fine-cell interiors and item atlas, no imported art."""
from pathlib import Path
import math
import random
from PIL import Image,ImageDraw

ROOT=Path(__file__).resolve().parents[2]/"game/art/facilities"
ROOT.mkdir(parents=True,exist_ok=True)
DARK="#3c302b"

def rect(d,x,y,w,h,c):
    if w>0 and h>0:d.rectangle((x,y,x+w-1,y+h-1),fill=c)
def poly(d,pts,c,edge=None):d.polygon(pts,fill=c,outline=edge)
def line(d,pts,c,w=1):d.line(pts,fill=c,width=w,joint="curve")
def ellipse(d,box,c,edge=None):d.ellipse(box,fill=c,outline=edge)
def panel(d,x,y,w,h,body,light,shade):
    rect(d,x,y,w,h,shade);rect(d,x+1,y+1,w-2,h-2,body)
    rect(d,x+1,y+1,w-2,1,light);rect(d,x+1,y+h-2,w-2,1,shade)
def wood(d,x,y,w,h,r,shade="#795134",base="#b48650",lit="#d6af6c"):
    panel(d,x,y,w,h,base,lit,shade)
    if w>=6 and h>=4:
        for i in range(max(2,w//4)):
            xx=r.randrange(x+2,x+w-3);yy=r.randrange(y+2,y+h-1)
            rect(d,xx,yy,min(r.randint(1,5),x+w-xx-1),1,shade)

def masonry(d,x,y,w,h,r,wall=False):
    grout="#4e4b40" if wall else "#827763"
    colors=["#9d9681","#a49a85","#b1a790","#877f72","#ad9a81"] if wall else ["#c9b698","#c4ac8d","#bba98b","#d1b99a","#bcae93","#c3b39f"]
    rect(d,x,y,w,h,grout)
    for yy in range(y,y+h,8):
        xx=x-6*((yy-y)//8%2)
        while xx<x+w:
            a=max(xx,x);b=min(xx+12,x+w)
            hh=min(7,y+h-yy)
            if b-a>1:
                co=r.choice(colors)
                rect(d,a,yy,b-a-1,hh,co);rect(d,a,yy,b-a-1,1,"#e5d0ae" if not wall else "#c1b19a")
                rect(d,a,yy+hh-1,b-a-1,1,"#a18c72" if not wall else "#746856")
                if b-a>6 and hh>3:
                    rect(d,a+r.randint(1,b-a-4),yy+r.randint(2,hh-2),r.randint(1,3),1,"#aa967d" if not wall else "#786b59")
            xx+=12

def planks(d,x,y,w,h,r):
    rect(d,x,y,w,h,"#745332")
    for yy in range(y,y+h,8):
        xx=x
        while xx<x+w:
            length=min(x+w-xx,r.randint(18,31))
            wood(d,xx,yy,length,min(8,y+h-yy),r)
            xx+=length

def carpet(d,x,y,w,h,base,trim,inset,r):
    rect(d,x-1,y-1,w+2,h+2,"#9f856e")
    rect(d,x,y,w,h,base);rect(d,x+2,y+2,w-4,h-4,trim)
    rect(d,x+4,y+4,w-8,h-8,inset);rect(d,x+6,y+6,w-12,h-12,base)
    for xx in range(x+4,x+w-3,5):
        rect(d,xx,y,2,2,trim);rect(d,xx,y+h-2,2,2,trim)
    for yy in range(y+10,y+h-8,12):
        for xx in range(x+10,x+w-8,15):
            poly(d,[(xx,yy-3),(xx+4,yy),(xx,yy+3),(xx-4,yy)],inset)
            rect(d,xx-1,yy-1,2,2,trim)
    for i in (0,1):
        for xx in range(x+3,x+w-3,4):
            rect(d,xx,y-1 if i==0 else y+h,1,1,trim)

def lantern(d,x,y):
    rect(d,x-1,y,8,11,"#594331")
    rect(d,x+1,y+2,4,6,"#d18a43")
    rect(d,x+2,y+3,2,4,"#ffe096")
    rect(d,x,y+1,6,1,"#bfa06d");rect(d,x,y+8,6,1,"#43322e")
    rect(d,x+2,y+10,2,1,"#654e3b")

def frame(d,w,h,r,stable=False):
    # First/last collision rows exactly match walls; southern two cells open.
    for x,y,ww,hh in [(0,0,w,16),(0,16,16,h-32),(w-16,16,16,h-32),
        (0,h-16,192,16),(224,h-16,w-224,16)]:
        masonry(d,x,y,ww,hh,r,True)
    base="#754b2f" if stable else "#524940"
    lit="#b98855" if stable else "#b8ab93"
    rect(d,16,10,w-32,6,base);rect(d,16,10,w-32,2,lit)
    rect(d,10,16,6,h-32,base);rect(d,10,16,2,h-32,lit)
    rect(d,w-16,16,6,h-32,base);rect(d,w-12,16,2,h-32,lit)
    # Interior contact shadows sit inside wall boundaries, not across the path.
    rect(d,16,16,w-32,2,"#95805f" if stable else "#a18f77")
    rect(d,16,18,2,h-35,"#95805f" if stable else "#a18f77")
    rect(d,w-18,18,2,h-35,"#95805f" if stable else "#a18f77")
    # Back-wall frames face inward. A few lanterns and bright stained inlays.
    for x in [22,102,182,262,342,385]:
        wood(d,x,0,8,16,r,base,"#936542","#c49c64")
        if x!=385:lantern(d,x+1,4)
    for x in [45,125,205,285,365]:
        rect(d,x,1,23,11,DARK);rect(d,x+2,2,19,8,"#9b7954" if stable else "#426d7b")
        rect(d,x+3,3,7,5,"#d0ad72" if stable else "#83adb3")
        rect(d,x+12,3,7,5,"#d6b77c" if stable else "#b1d1c5")
        rect(d,x+10,2,2,8,"#68503a")
        rect(d,x+1,11,21,2,"#c0a27c")
    for y in range(35,h-26,48):
        wood(d,0,y,16,8,r);wood(d,w-16,y,16,8,r)
    # Open threshold precisely x192..223, no decorative blocking door slab.
    rect(d,192,h-16,32,16,"#95816a" if stable else "#b4a78b")
    for yy in [h-15,h-10,h-4]:
        rect(d,193,yy,30,2,"#d0ba95")
        rect(d,193,yy+2,30,1,"#756048")
    wood(d,188,h-16,4,16,r);wood(d,224,h-16,4,16,r)
    rect(d,192,h-2,32,2,"#806b54")

def market_floor():
    im=Image.new("RGBA",(416,320),"#c9b698");d=ImageDraw.Draw(im);r=random.Random(7401)
    masonry(d,16,16,384,288,r)
    # Stone central avenue with fine brass border and inlaid geometric compass.
    rect(d,158,18,2,286,"#8e7759");rect(d,160,18,2,286,"#e0c495")
    rect(d,254,18,2,286,"#8e7759");rect(d,252,18,2,286,"#e0c495")
    for y in range(40,290,24):
        for x in [159,254]:
            poly(d,[(x,y-2),(x+3,y),(x,y+2),(x-3,y)],"#ac865a")
    cx,cy=208,132
    ellipse(d,(cx-31,cy-31,cx+31,cy+31),"#9a8b73","#665b4c")
    ellipse(d,(cx-27,cy-27,cx+27,cy+27),"#d8c6a5","#aa824f")
    ellipse(d,(cx-20,cy-20,cx+20,cy+20),"#728e8a","#4a6f70")
    poly(d,[(cx,cy-18),(cx+5,cy-5),(cx+19,cy),(cx+5,cy+5),(cx,cy+18),(cx-5,cy+5),
            (cx-19,cy),(cx-5,cy-5)],"#e5c27b","#98794b")
    ellipse(d,(cx-3,cy-3,cx+3,cy+3),"#e9d8a9","#806746")
    # Colour-coded, reusable stall spaces; all patterned fabric is walkable.
    palettes=[("#617f80","#e7c783","#345a61"),("#8f4b52","#d8aa70","#663843"),("#8e824e","#e8cb8c","#646741"),
              ("#5f7591","#d4b77a","#465b7c"),("#a05d4d","#e0bd79","#76443d"),("#658765","#c4c48a","#4d6852")]
    for j,y in enumerate([4,10,15]):
        for i,x in enumerate([2,18]):
            base,trim,ink=palettes[j*2+i]
            carpet(d,x*16-3,y*16-16,102,65,base,trim,ink,r)
    carpet(d,160,25,96,44,"#496d78","#dfbf77","#31545f",r)
    # Sober golden route arrows indicating queue/central corridor.
    for y in [217,261]:
        poly(d,[(208,y-7),(215,y),(212,y),(212,y+6),(204,y+6),(204,y),(201,y)],"#bca17c")
    frame(d,*im.size,r)
    im.save(ROOT/"market_floor.png",optimize=True)

def straw(d,x,y,w,h,r,n):
    rect(d,x,y,w,h,"#b69c69")
    for yy in range(y+1,y+h-1,4):
        for xx in range(x+1,x+w-1,5):
            if r.random()<.58:rect(d,xx,yy,min(3,x+w-xx),1,"#a78d60")
    for _ in range(n):
        xx=r.randrange(x+2,x+w-2);yy=r.randrange(y+2,y+h-2)
        dx=r.choice([-4,-3,3,4]);dy=r.choice([-2,-1,1,2])
        end=(max(x+1,min(x+w-2,xx+dx)),max(y+1,min(y+h-2,yy+dy)))
        line(d,[(xx,yy),end],r.choice(["#ccb17a","#d9c087","#e7ce90","#a78b56","#967b51"]))

def stable_floor():
    im=Image.new("RGBA",(416,288),"#b49a70");d=ImageDraw.Draw(im);r=random.Random(7402)
    masonry(d,16,16,384,256,r)
    # A true 8-cell wide clear aisle, handsome timber mats and sandy stalls.
    planks(d,145,16,126,256,r)
    rect(d,143,16,3,256,"#71513c");rect(d,271,16,3,256,"#71513c")
    rect(d,145,16,1,256,"#e1ba7a");rect(d,270,16,1,256,"#e1ba7a")
    for x in [20,277]:
        for y in [34,148]:
            straw(d,x,y,119,90 if y==34 else 88,r,520)
            # Stall timber edging is flush with flooring along the aisle.
            rect(d,x,y,119,3,"#977b4e");rect(d,x,y+3,119,1,"#d2b37d")
            for yy in [y+8,y+62]:
                rect(d,x+2,yy,2,9,"#d1af73")
        # Ground under the real solid low fence divider.
        wood(d,x,8*16,119,16,r,"#755337","#a77d4e","#dfac6a")
    # A small central hoof emblem engraved into the flooring.
    cx,cy=208,220
    for px in [cx-13,cx+5]:
        ellipse(d,(px,cy-9,px+9,cy+5),"#6e5236","#c59c61")
        rect(d,px+3,cy-9,3,6,"#bb8d53")
    frame(d,*im.size,r,True)
    im.save(ROOT/"stables_floor.png",optimize=True)

# Item atlases: same 112x64 grid, source anchor (56,58), foot widths in cells.
def item_canvas(slot):
    im=Image.new("RGBA",(112,64));return im,ImageDraw.Draw(im),random.Random(7550+slot)
def shadow(d,x,y,w,h):
    ellipse(d,(x,y,x+w-1,y+h-1),(38,29,25,65))
def counter(d,r,x,w):
    shadow(d,x+1,52,w-2,8)
    wood(d,x+1,35,w-2,23,r,"#60402c","#926038","#c99659")
    for i in range(x+5,x+w-5,14):
        panel(d,i,43,10,12,"#9b673e","#c58c54","#65432e")
    wood(d,x,29,w,17,r,"#62412d","#c49359","#efc482")
    rect(d,x+2,43,w-4,2,"#70482e")
def bin(d,x,y,w,h,r,fruit):
    wood(d,x,y,w,h,r,"#62432f","#aa7b4a","#deb678")
    rect(d,x+2,y+2,w-4,h-5,"#6e4a31")
    for xx in range(x+3,x+w-3,4):
        for yy in range(y+3,y+h-4,4):
            c=r.choice(fruit)
            ellipse(d,(xx,yy,xx+3,yy+3),c,"#796044")
            d.point((xx+1,yy),fill="#f4d18a")
    rect(d,x+1,y+h-3,w-2,2,"#c1945d")
def market_bar(d,r):
    counter(d,r,8,96)
    bin(d,12,24,20,16,r,["#bd4540","#d95946","#ed8950","#9eb344"])
    bin(d,34,25,20,14,r,["#6b9545","#8aab58","#c6ba59"])
    # Stacked colourful bolts of cloth and auction reference ledger.
    for i,c in enumerate(["#876394","#5f8c9a","#c38c4d"]):
        panel(d,59+i*2,36-i*4,17,5,c,"#e1c69c","#6b4d44")
    panel(d,81,27,17,12,"#ddc59c","#f2ddb5","#74573d")
    line(d,[(89,28),(89,36)],"#92795a")
    for y in range(29,35,2):
        rect(d,83,y,5,1,"#a18b68");rect(d,91,y,5,1,"#a18b68")
def small_table(d,r,stable):
    shadow(d,40,52,32,8)
    if stable:
        for x,y,w in [(39,40,18),(55,40,18),(47,26,18)]:
            panel(d,x,y,w,17,"#c5a75f","#e7cf86","#8a6d40")
            for yy in range(y+3,y+15,3):line(d,[(x+2,yy),(x+w-3,yy-1)],"#d7bc73")
            rect(d,x+w//2-1,y+1,2,15,"#89613b")
        return
    wood(d,40,40,32,18,r)
    for x,y in [(41,30),(55,23)]:
        bin(d,x,y,16,17,r,["#8b9b66","#c4a35a","#b66e4d"])
    rect(d,40,43,32,2,"#d5a666")
def wardrobe(d,r,stable):
    shadow(d,47,51,18,8)
    wood(d,48,17,16,41,r,"#64472f","#a37144","#deb075")
    rect(d,49,22,14,31,"#684b35")
    for yy in [31,42,52]:rect(d,49,yy,14,2,"#b58855")
    if stable:
        for x in [51,58]:
            ellipse(d,(x,23,x+4,33),"#654233","#d5a361")
            line(d,[(x+2,30),(x+2,39)],"#af824f",2)
        rect(d,51,44,10,3,"#a68b70")
    else:
        for x,y,c in [(50,24,"#b57150"),(56,24,"#778c9c"),(52,35,"#d4ab65"),(58,35,"#8f976c"),(51,46,"#b98860")]:
            panel(d,x,y,5,6,c,"#e0bf9a","#684d3c")
def cask(d,r,stable):
    shadow(d,48,51,17,8)
    poly(d,[(50,38),(62,38),(65,42),(65,55),(61,58),(51,58),(47,55),(47,42)],"#a77743",DARK)
    ellipse(d,(48,36,64,43),"#bf9a5d",DARK)
    if stable:
        rect(d,50,37,13,3,"#dfc281")
    else:
        for x,c in [(51,"#b64f43"),(55,"#da9460"),(59,"#889b4c")]:
            ellipse(d,(x,37,x+3,40),c)
    line(d,[(50,46),(62,46)],"#62564a",2);line(d,[(50,53),(62,53)],"#62564a",2)
    rect(d,51,44,2,10,"#d2a266")
def stables_bar(d,r):
    shadow(d,8,51,96,8)
    # Long split feed/water trough: both sections are solid native footprint.
    wood(d,8,27,96,31,r,"#6c4a31","#a87947","#ddb074")
    poly(d,[(12,29),(100,29),(95,46),(17,46)],"#654a36",DARK)
    poly(d,[(14,30),(54,30),(52,43),(18,43)],"#bba063")
    for _ in range(50):
        x=r.randrange(16,53);y=r.randrange(31,43)
        line(d,[(x,y),(min(53,x+3),max(30,y-1))],r.choice(["#e7d08b","#cfb26e","#a88b4f"]))
    poly(d,[(58,30),(98,30),(94,43),(59,43)],"#486e78")
    for y in [33,37,40]:
        line(d,[(61,y),(75,y-1),(89,y),(94,y-1)],"#91b8bd")
    wood(d,53,27,4,20,r)
    wood(d,8,45,96,13,r,"#65452f","#a47745","#e0b374")
    for x in range(12,101,16):
        rect(d,x,48,3,8,"#655342");rect(d,x+1,48,1,7,"#b7a481")
def fence(d,r,stable):
    shadow(d,24,52,64,7)
    if not stable:
        wood(d,24,38,64,16,r)
        for x in [28,80]:wood(d,x,51,6,7,r)
        return
    for x in [24,43,65,82]:
        wood(d,x,29,6,29,r,"#61452e","#af7e49","#dcb06f")
        rect(d,x,29,6,2,"#e2be86")
    for y in [34,44]:
        wood(d,26,y,60,6,r,"#64452d","#bb8b51","#e2b678")
        for x in [44,66]:rect(d,x,y+1,2,2,"#594b3d")
def unused_fireplace(d,r):
    shadow(d,40,52,32,8)
    masonry(d,40,23,32,35,r,True)
    rect(d,47,40,18,17,"#47312a")
    poly(d,[(48,53),(51,46),(54,50),(56,42),(60,51),(64,46),(64,55),(48,55)],"#e8984d")
def make_atlas(slug):
    stable=slug=="stables"
    funcs=[stables_bar if stable else market_bar,unused_fireplace,
        lambda d,r:small_table(d,r,stable),lambda d,r:wardrobe(d,r,stable),
        lambda d,r:cask(d,r,stable),lambda d,r:fence(d,r,stable)]
    atlas=Image.new("RGBA",(336,128))
    for i,func in enumerate(funcs):
        im,d,r=item_canvas(i);func(d,r);atlas.paste(im,((i%3)*112,(i//3)*64))
    atlas.save(ROOT/(slug+"_items.png"),optimize=True)

market_floor();stable_floor();make_atlas("market");make_atlas("stables")
