"""Original 1:2 pixel-art vectors for the 24 x 18 native inn. No source
textures are fetched. Regenerate with python tools/inn_art.py from repo root.
The cutaway follows the actual two-cell threshold and furniture rectangles.
"""
from pathlib import Path
import random

R=random.Random(516)
A=[]
def rect(x,y,w,h,c,op=1):
    A.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{c}" opacity="{op}"/>')
def poly(points,c,op=1):
    A.append(f'<polygon points="{" ".join(f"{x},{y}" for x,y in points)}" fill="{c}" opacity="{op}"/>')
def line(a,b,c,n=1):
    A.append(f'<path d="M{a[0]} {a[1]}L{b[0]} {b[1]}" stroke="{c}" stroke-width="{n}" fill="none"/>')
def stone(x,y,w,h):
    rect(x,y,w,h,"#48443b")
    for j in range(0,h,6):
        i=-(j//6%2)*5
        while i<w:
            a=max(0,i);b=min(w,i+10)
            col=R.choice(["#847a69","#948877","#9f8d77","#8c7e70","#7c7669"])
            if b-a>1:
                rect(x+a,y+j,b-a-1,min(5,h-j),col)
                rect(x+a,y+j,b-a-1,1,"#d1b894",.45)
                if b-a>4 and h-j>2:rect(x+a+2,y+j+2,2,1,"#4f4b43",.45)
            i+=10
def timber(x,y,w,h):
    rect(x,y,w,h,"#523a2d");rect(x+1,y+1,w-2,h-2,"#945d3b")
    rect(x+1,y+1,w-2,1,"#c99559")
    for i in range(10):
        if w>5 and h>4:
            ax=x+R.randrange(2,w-2);ay=y+R.randrange(2,h-1)
            rect(ax,ay,min(w-ax+x-1,R.randrange(1,4)),1,"#63442e",.6)
def rug(x,y,w,h):
    rect(x-2,y-2,w+4,h+4,"#352c26",.6);rect(x,y,w,h,"#823b42")
    rect(x+2,y+2,w-4,h-4,"#ca985a");rect(x+4,y+4,w-8,h-8,"#572d3c")
    rect(x+6,y+6,w-12,h-12,"#864b46")
    for yy in range(y+10,y+h-9,11):
        for xx in range(x+10,x+w-9,11):
            poly([(xx,yy-3),(xx+4,yy),(xx,yy+3),(xx-4,yy)],"#c78e5a")
            rect(xx-1,yy-1,3,2,"#99474a")
    for i in range(x+3,x+w-3,4):
        rect(i,y-1,1,2,"#e4b776");rect(i,y+h,1,2,"#e4b776")
def plank_floor():
    rect(0,0,384,288,"#332a25")
    for y in range(16,272,8):
        x=16
        while x<368:
            w=min(368-x,R.randrange(18,34));c=R.choice(["#aa7447","#956139","#a06a43","#ad7b4c","#99633c","#bb8756"])
            rect(x,y,w-1,7,c)
            rect(x,y,w-1,1,"#daaa6c",.70)
            rect(x+1,y+6,w-2,1,"#68422d",.75)
            for _ in range(3):
                if w>5:
                    dx=R.randrange(2,w-3);dy=R.randrange(2,6)
                    rect(x+dx,y+dy,min(w-dx-1,R.randrange(2,6)),1,"#724a30",.55)
            x+=w
    # Red-gold main runner and alcove rugs. They aren't blocking tiles.
    rug(176,63,38,207)
    for x in [36,116,260]:
        for y in [94,174]:rug(x,y,54,60)
    rug(301,151,46,74)
    # Back and side perimeter exactly follows first/last collision row.
    stone(0,0,384,16);stone(0,16,16,256);stone(368,16,16,256)
    stone(0,272,176,16);stone(208,272,176,16)
    rect(16,7,352,9,"#594033");rect(16,7,352,2,"#c7a375")
    rect(10,16,6,256,"#654633");rect(368,16,6,256,"#654633")
    rect(10,16,2,256,"#b08a5b");rect(372,16,2,256,"#b08a5b")
    rect(16,16,352,3,"#34271f",.7);rect(16,19,3,253,"#39291e",.45);rect(365,19,3,253,"#39291e",.45)
    # Ornate windows: yellow glass, wooden frames, crossbars and sills.
    for x in [38,111,191,265,330]:
        rect(x-1,0,26,13,"#3d2c24")
        rect(x+2,2,20,8,"#b9713c");rect(x+3,3,8,6,"#e9b766");rect(x+13,3,8,6,"#ffd78a")
        rect(x+11,2,2,9,"#71492c");rect(x+2,6,20,1,"#c79558")
        rect(x-1,11,26,3,"#c8a47a")
    # Wall posts and lanterns with hand-authored pixel glow.
    for x in [17,77,151,226,301,357]:
        timber(x,0,8,16);rect(x+2,7,4,5,"#523526");rect(x+3,8,2,3,"#ffc360")
        rect(x+2,6,4,1,"#2f2922")
    for y in [48,96,144,192,240]:
        timber(0,y,16,8);timber(368,y,16,8)
    for x,w in [(0,176),(208,176)]:
        rect(x,271,w,3,"#d4b28b");rect(x,274,w,2,"#473d33");rect(x,286,w,1,"#a39981")
    # Two-tile double door: open sill x=176..207; both lanes are traversable.
    for i in range(2):
        xx=176+i*16
        rect(xx,272,16,16,"#8a6544");rect(xx,273,16,2,"#d6b17c");rect(xx,279,16,2,"#705339");rect(xx,285,16,2,"#d6b17c")
        rect(xx+3,276,2,1,"#ccb184");rect(xx+12,283,2,1,"#c3a36a")
    timber(173,269,3,19);timber(208,269,3,19)
def finish(path,w,h):
    Path(path).write_text(f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" shape-rendering="crispEdges">\n'+"\n".join("".join(A[i:i+24]) for i in range(0,len(A),24))+"\n</svg>\n")
    A.clear()
def shadow(x,y,w,h):
    poly([(x+3,y),(x+w-3,y),(x+w,y+3),(x+w-2,y+h),(x+3,y+h),(x,y+3)],"#2e2925",.65)
def mug(x,y):
    rect(x,y,5,5,"#54362b");rect(x+1,y+1,3,4,"#dec49a");rect(x+1,y+1,3,2,"#f2d594");rect(x+5,y+1,2,3,"#9f7856")
def bottle(x,y,c):
    rect(x+1,y,2,3,"#d6b78a");rect(x,y+3,4,7,c);rect(x+1,y+5,2,3,"#f3d9a1");rect(x+1,y+3,1,2,"#d99d63",.7)
def dish(x,y):
    poly([(x,y+2),(x+2,y),(x+8,y),(x+10,y+2),(x+10,y+6),(x+8,y+8),(x+2,y+8),(x,y+6)],"#dac8a6")
    rect(x+2,y+2,5,4,"#8b4e36");rect(x+3,y+1,3,2,"#dfad58");rect(x+7,y+4,2,2,"#c5b35c")
def table(x,y):
    shadow(x+4,y+43,40,16)
    timber(x+8,y+31,5,24);timber(x+35,y+31,5,24)
    poly([(x+7,y+19),(x+40,y+19),(x+43,y+23),(x+43,y+39),(x+38,y+44),(x+9,y+44),(x+5,y+39),(x+5,y+25)],"#67412e")
    poly([(x+8,y+18),(x+39,y+18),(x+42,y+22),(x+42,y+36),(x+38,y+41),(x+10,y+41),(x+6,y+36),(x+6,y+23)],"#b77744")
    rect(x+9,y+18,29,2,"#dfaa70");rect(x+9,y+29,31,1,"#865336")
    rect(x+9,y+36,29,1,"#875132");rect(x+12,y+25,20,1,"#d59d5f")
    dish(x+11,y+22);dish(x+28,y+30);mug(x+28,y+20);mug(x+10,y+32)
def counter():
    shadow(6,43,116,16);rect(8,25,112,30,"#573325")
    for x in range(10,118,18):
        timber(x,33,min(16,119-x),21)
        rect(x+3,36,min(10,116-x),13,"#785032");rect(x+4,37,min(9,115-x),1,"#c5935a")
    rect(7,22,114,12,"#bf8450");rect(7,22,114,2,"#e5af69")
    for x in range(11,117,13):rect(x,28,8,1,"#825130")
    for x in [16,49,77,108]:mug(x,23)
    for x,c in [(30,"#765f46"),(38,"#9c4644"),(88,"#627345"),(95,"#a45b3a")]:bottle(x,14,c)
    dish(60,22)
def fireplace(x,y):
    shadow(x+6,y+43,36,16);stone(x+7,y+9,34,41)
    rect(x+4,y+34,40,4,"#b9a58f");rect(x+4,y+33,40,1,"#ead1a0")
    poly([(x+12,y+38),(x+14,y+33),(x+34,y+33),(x+36,y+38),(x+36,y+55),(x+12,y+55)],"#302625")
    rect(x+14,y+49,20,7,"#813929")
    poly([(x+15,y+52),(x+18,y+47),(x+20,y+48),(x+21,y+39),(x+25,y+47),(x+28,y+43),(x+29,y+50),(x+33,y+47),(x+34,y+54),(x+16,y+55)],"#e47728")
    poly([(x+20,y+54),(x+22,y+48),(x+24,y+52),(x+27,y+49),(x+30,y+54)],"#ffdb71")
    stone(x+4,y+55,40,4)
def wardrobe(x,y):
    shadow(x+4,y+49,24,10);timber(x+7,y+14,18,42);rect(x+6,y+14,20,3,"#c89157")
    for xx in [9,17]:
        rect(x+xx,y+19,7,30,"#775032");rect(x+xx+1,y+20,5,12,"#a56c42")
        rect(x+xx+1,y+35,5,12,"#94613e");rect(x+xx+4,y+34,1,3,"#e6c782")
def barrel(x,y):
    shadow(x,y+26,18,7);poly([(x+3,y),(x+15,y),(x+17,y+5),(x+18,y+23),(x+15,y+29),(x+3,y+29),(x,y+23),(x+1,y+5)],"#764c32")
    rect(x+3,y+3,12,24,"#b57842");rect(x+5,y+5,3,20,"#d8a264");rect(x+11,y+6,1,20,"#865635")
    for yy in [7,21]:rect(x+1,y+yy,16,3,"#4c4540");rect(x+2,y+yy,15,1,"#ad855f")
def bench(x,y):
    shadow(x+6,y+47,36,12);timber(x+6,y+24,36,24);rect(x+7,y+25,34,3,"#d49a5d")
    rect(x+9,y+31,30,10,"#8d4b40");rect(x+10,y+32,28,2,"#c78057")
    timber(x+8,y+45,5,10);timber(x+35,y+45,5,10)
def stool(x,y):
    shadow(x+5,y+29,14,7);timber(x+6,y+19,12,13)
    poly([(x+5,y+14),(x+18,y+14),(x+21,y+17),(x+21,y+23),(x+18,y+26),(x+5,y+26),(x+3,y+23),(x+3,y+17)],"#713a32")
    rect(x+6,y+15,12,8,"#a96a4a");rect(x+6,y+15,12,1,"#e2af6f")
if __name__=="__main__":
    plank_floor();finish("game/art/inn_cutaway.svg",384,288)
    counter();fireplace(128,0);table(176,0);wardrobe(224,0)
    barrel(5,88);barrel(23,94);barrel(15,100);bench(48,64);stool(96,64)
    finish("game/art/inn_furniture.svg",256,128)
