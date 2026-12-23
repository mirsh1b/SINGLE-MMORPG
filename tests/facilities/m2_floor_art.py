"""Original Godot top-down pixel-art floors. Native source 16 pixels per fine tile.
No imported reference textures; exact 24x18 boundary and southern two-cell opening.
The drawing is presentation only, all blocked props originate from native plans.
"""
from pathlib import Path
from PIL import Image,ImageDraw
from random import Random
import sys

W,H=384,288
class Canvas:
    def __init__(self,slug):
        self.b=slug=="bank";self.r=Random(8829 if self.b else 6731)
        self.img=Image.new("RGB",(W,H));self.d=ImageDraw.Draw(self.img)
        self.p= {
            "stone": ("#8d9087","#929991","#a5aa9a","#9ba095","#858d86","#a2a795","#b1b19e") if self.b else ("#a8977b","#b5a58b","#b7aa91","#a79880","#bcac8f","#ad9c84","#baa98d"),
            "grout":"#626d69" if self.b else "#746951",
            "hi":"#c3c4ad" if self.b else "#dfd0aa",
            "lo":"#7b857b" if self.b else "#918268",
            "wall":("#5c6870","#66717a","#768182","#848d8a","#6f7878","#939d98") if self.b else ("#766c59","#897c67","#9e9277","#8f826b","#a3977d","#8c856e"),
            "dark":"#333f48" if self.b else "#4b4438",
            "brass":"#d4b77a" if self.b else "#ddb07a",
            "brassDark":"#8d7653",
            "rug":"#385c55" if self.b else "#594654",
            "rugShadow":"#293d3d" if self.b else "#473640",
            "accent":"#80bca4" if self.b else "#deb580",
        }
    def rect(self,x,y,w,h,c):
        if w>0 and h>0:self.d.rectangle((x,y,x+w-1,y+h-1),fill=c)
    def line(self,a,b,c):self.d.line((a,b),fill=c)
    def poly(self,pts,c):self.d.polygon(pts,fill=c)
    def point(self,x,y,c):self.d.point((x,y),fill=c)
    def stone(self,x,y,w,h,wall=False):
        a=self.p
        self.rect(x,y,w,h,a["dark"] if wall else a["grout"])
        # Ornamented stone blocks; every mortar seam has physical depth and
        # tiny clusters of surface grain rather than single-pixel white noise.
        bh,bw=(7,15) if wall else (16,16)
        for jj in range(0,h,bh):
            start=-(jj//bh%2)*(bw//2) if wall else 0
            for ii in range(start,w,bw):
                sx=max(0,ii);ex=min(w,ii+bw-1);ey=min(h,jj+bh-1)
                if ex<=sx or ey<=jj:continue
                xx=x+sx;yy=y+jj;tw=ex-sx;th=ey-jj
                c=self.r.choice(a["wall"] if wall else a["stone"])
                self.rect(xx,yy,tw,th,c)
                self.rect(xx,yy,tw,1,a["hi"])
                self.rect(xx,yy,1,th,a["hi"])
                self.rect(xx,yy+th-1,tw,1,a["lo"])
                self.rect(xx+tw-1,yy,1,th,a["lo"])
                if tw>6 and th>4:
                    for _ in range(2 if wall else 3):
                        ix=xx+self.r.randrange(2,tw-2);iy=yy+self.r.randrange(2,th-1)
                        self.rect(ix,iy,min(self.r.randrange(1,4),xx+tw-1-ix),1,a["lo"] if self.r.randrange(3)==0 else a["hi"])
                if not wall and tw==15 and th==15 and self.r.randrange(4)==0:
                    ix=xx+self.r.randrange(3,8);iy=yy+self.r.randrange(3,7)
                    self.line((ix,iy),(ix+3,iy+1),a["lo"]);self.line((ix+3,iy+1),(ix+5,iy+4),a["lo"])
    def rim(self,x,y,w,h,theme,secondary):
        # Unobstructed inlay; the design is drawn on the floor, no shadow of
        # a virtual obstacle or misleading raised platform.
        a=self.p
        self.rect(x,y,w,h,a["rugShadow"]);self.rect(x+1,y+1,w-2,h-2,secondary)
        self.rect(x+3,y+3,w-6,h-6,a["brass"])
        self.rect(x+4,y+4,w-8,h-8,a["rugShadow"])
        self.rect(x+5,y+5,w-10,h-10,theme)
        for yy in range(y+8,y+h-7,4):
            self.rect(x+2,yy,1,2,a["brass"]);self.rect(x+w-3,yy,1,2,a["brass"])
        for xx in range(x+8,x+w-7,4):
            self.rect(xx,y+2,2,1,a["brass"]);self.rect(xx,y+h-3,2,1,a["brass"])
        for yy in range(y+11,y+h-8,6):
            for xx in range(x+9,x+w-7,9):
                if self.r.randrange(5)==0:self.rect(xx,yy,2,1,secondary)
    def emblem(self,x,y,c,shape):
        a=self.p
        self.poly([(x,y-8),(x+8,y),(x,y+8),(x-8,y)],a["rugShadow"])
        self.poly([(x,y-7),(x+7,y),(x,y+7),(x-7,y)],a["brass"])
        self.poly([(x,y-5),(x+5,y),(x,y+5),(x-5,y)],c)
        if shape=="coin":
            self.rect(x-2,y-2,5,5,a["brassDark"]);self.rect(x-1,y-2,3,5,a["brass"]);self.rect(x-2,y-1,5,3,a["brass"])
            self.rect(x,y-1,1,3,a["dark"])
        else:
            self.line((x-2,y+2),(x+3,y-3),a["brass"]);self.line((x+2,y+2),(x-3,y-3),a["brass"])
            self.line((x-3,y+1),(x-1,y+3),a["hi"]);self.line((x+1,y+3),(x+3,y+1),a["hi"])
    def pillar(self,x,y,w,h):
        a=self.p
        self.rect(x,y,w,h,a["dark"]);self.rect(x+1,y+1,w-2,h-2,a["wall"][-1])
        self.rect(x+2,y+2,w-4,h-4,a["wall"][1]);self.rect(x+1,y+1,w-2,1,a["brass"])
        self.rect(x+2,y+2,2,h-4,a["hi"]);self.rect(x+w-3,y+2,2,h-4,a["wall"][0])
    def window(self,x):
        a=self.p
        self.rect(x,1,24,13,a["dark"]);self.rect(x+1,2,22,10,a["brassDark"])
        c="#9fcebd" if self.b else "#f2cd88"
        self.rect(x+3,3,18,8,"#4f756e" if self.b else "#765438")
        for i in [3,13]:
            self.rect(x+i,3,7,7,c);self.rect(x+i,3,7,1,a["hi"]);self.rect(x+i+1,5,2,5,"#dbebcc" if self.b else "#ffdea0")
        self.rect(x+11,2,2,10,a["dark"]);self.rect(x+1,12,22,1,a["brass"])
    def lantern(self,x,y):
        a=self.p
        self.rect(x-1,y,7,8,a["dark"]);self.rect(x,y+1,5,5,a["brassDark"]);self.rect(x+1,y+2,3,3,"#ffd989")
        self.rect(x+2,y+2,1,2,"#fff1c7");self.rect(x,y+7,5,1,a["brass"])
    def build(self):
        a=self.p
        self.rect(0,0,W,H,a["dark"])
        self.stone(16,16,352,256)
        # Back-office flooring: cool bank vault service court or warm registrar's
        # area. This is purely flat; actual furniture is rendered above.
        if self.b:
            self.rim(147,19,90,90,"#547970","#37615a")
            self.rim(151,115,82,152,"#497368","#2e5650")
            for y in range(132,262,24):self.emblem(192,y,"#6e9684","coin")
            left,right=("#3f6b62","#456e65")
            frames=("#6e8878","#759182")
        else:
            self.rim(142,19,100,77,"#5d6071","#404858")
            self.rim(151,103,82,164,"#65515b","#4e3b46")
            for y in range(121,259,27):self.emblem(192,y,"#84666a","sword")
            left,right=("#3d677e","#84524d")
            frames=("#608698","#a2776b")
        # Six by five queue positions; each inlay sits exactly on a reachable
        # source-cell center, no furniture is painted into it.
        for xleft,col,fr in [(38,left,frames[0]),(246,right,frames[1])]:
            self.rim(xleft,118,100,151,col,fr)
        for y in (8,10,12,14,16):
            for x in (3,5,7,16,18,20):
                self.emblem(x*16+8,y*16+8,"#507c6d" if self.b else ("#577d91" if x<12 else "#965e59"),"coin" if self.b else "sword")
        # Perimeter collision walls EXACTLY one cell; bottom doorway exactly x176..207.
        for x,y,w,h in [(0,0,384,16),(0,16,16,256),(368,16,16,256),
                         (0,272,176,16),(208,272,176,16)]:
            self.stone(x,y,w,h,True)
        self.rect(16,15,352,1,a["dark"]);self.rect(16,16,352,2,a["dark"])
        self.rect(16,18,352,1,a["lo"])
        for x in [16,86,158,218,292,356]:
            self.pillar(x,0,9,16);self.lantern(x+2,5)
        for x in [43,114,184,250,326]:self.window(x)
        for y in [38,83,128,173,218]:
            for x in [0,368]:
                self.pillar(x,y,16,10);self.lantern(x+5,y+1)
        # Broad entrance with inlaid bronze threshold (2 exact source cells).
        for x in [176,192]:
            self.rect(x,272,16,16,a["grout"]);self.rect(x,273,16,3,a["brass"]);self.rect(x,277,16,3,a["lo"])
            self.rect(x,282,16,2,a["brass"]);self.rect(x,286,16,2,a["hi"])
            self.rect(x+7,278,1,3,a["dark"])
        for x in [0,208]:
            self.rect(x,272,176,2,a["hi"]);self.rect(x,274,176,3,a["wall"][0]);self.rect(x,286,176,2,a["dark"])
        self.pillar(169,269,7,19);self.pillar(208,269,7,19)
        return self.img
if __name__=="__main__":
    slug,out=sys.argv[1:]
    assert slug in ("bank","arena")
    Canvas(slug).build().save(out,optimize=True)
