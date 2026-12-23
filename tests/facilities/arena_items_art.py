"""Original 1:2 pixel art for the arena registration hall.
Atlas: 336x128, six 112x64 frames in native Furnishing enum order.
Lower-center pivot (56,58). All furniture has the room plan's physical width.
"""
from pathlib import Path
from PIL import Image,ImageDraw
from random import Random
import sys
atlas=Image.new("RGBA",(336,128))
def make(slot):
    im=Image.new("RGBA",(112,64));d=ImageDraw.Draw(im);rng=Random(632+slot)
    black="#312b31";dark="#5e3d35";wood="#926041";oak="#c08a57";light="#e3b67d";gold="#e8bc66";brass="#a88651"
    blue="#527f9b";blueD="#36566e";red="#a05551";redD="#673b45";linen="#ead7ad";sil="#b4aab0"
    def R(x,y,w,h,c):
        if w>0 and h>0:d.rectangle((x,y,x+w-1,y+h-1),fill=c)
    def P(pts,c):d.polygon(pts,fill=c)
    def L(a,b,c):d.line((a,b),fill=c)
    def shadow(x,y,w,h):
        P([(x+3,y),(x+w-4,y),(x+w-1,y+3),(x+w-3,y+h-1),(x+3,y+h-1),(x,y+3)],(41,32,28,88))
    def timber(x,y,w,h,top=oak):
        R(x,y,w,h,black);R(x+1,y+1,w-2,h-2,top);R(x+1,y+1,w-2,1,light)
        R(x+2,y+h-2,w-4,1,dark)
        if w>8 and h>5:
            for i in range(max(3,(w*h)//70)):
                xx=x+rng.randrange(2,w-3);yy=y+rng.randrange(2,h-2);R(xx,yy,min(3,x+w-2-xx),1,wood)
    def book(x,y,c):
        R(x,y,7,5,black);R(x+1,y+1,5,3,c);R(x+1,y+1,5,1,light);R(x+5,y+2,1,2,linen)
    def scroll(x,y):
        R(x,y,7,4,dark);R(x+1,y+1,5,2,linen);R(x,y,2,4,light);R(x+5,y,2,4,brass)
    def crest(x,y,c,shade):
        P([(x,y),(x+10,y),(x+10,y+6),(x+5,y+11),(x,y+6)],black)
        P([(x+1,y+1),(x+9,y+1),(x+9,y+6),(x+5,y+9),(x+1,y+6)],shade)
        R(x+2,y+2,7,1,gold);R(x+3,y+3,4,5,c);L((x+3,y+7),(x+7,y+3),linen)
    if slot==0:
        # Broad 5x1 registrar counter. Its low surface does not hide staff faces.
        shadow(16,54,80,5);timber(17,38,78,19,wood)
        timber(16,36,80,9,oak)
        for x in range(19,95,13):
            timber(x,46,11,9,wood);R(x+1,47,9,1,light);R(x+5,50,1,2,gold)
        R(16,36,80,2,light);R(17,43,78,1,dark)
        crest(20,27,blue,blueD);crest(81,27,red,redD)
        book(42,35,redD);scroll(57,36)
        R(48,34,8,6,linen);R(49,35,5,1,brass);R(50,37,5,1,brass)
        L((66,34),(70,29),sil);R(64,39,4,3,black)
        # Leg braces end at native anchor row.
        R(20,55,4,3,dark);R(88,55,4,3,dark)
    elif slot==1:
        # 2x2 trophy stand: upright trophy/crossed pennants on a stone plinth.
        shadow(40,52,32,7)
        P([(40,39),(71,39),(71,56),(41,56)],black);R(42,41,28,13,"#8a8477")
        R(42,41,28,2,"#c0b9a0");R(43,53,26,2,"#666960");R(45,46,22,6,"#a09985")
        R(40,37,32,5,black);R(41,38,30,3,"#bbb09b");R(41,38,30,1,"#e3d1a7")
        R(44,13,2,24,brass);R(66,13,2,24,brass);R(43,12,4,2,gold);R(65,12,4,2,gold)
        P([(46,14),(52,14),(52,27),(49,24),(46,27)],blueD);R(46,15,5,2,blue);P([(60,14),(66,14),(66,27),(63,24),(60,27)],redD);R(60,15,5,2,red)
        P([(51,14),(61,14),(61,21),(59,25),(57,26),(57,32),(62,33),(62,36),(50,36),(50,33),(55,32),(55,26),(52,24),(51,21)],black)
        R(52,15,8,6,gold);R(53,15,6,1,"#fff1c7");R(53,20,6,3,brass);R(55,23,2,11,gold);R(51,34,10,1,gold)
        R(48,17,3,2,gold);R(61,17,3,2,gold);R(49,19,2,3,brass);R(61,19,2,3,brass)
        R(49,46,14,4,dark);R(50,47,12,2,gold)
    elif slot==2:
        # 2x1 clerk writing desk with open registration book.
        shadow(40,53,32,6);timber(40,40,32,8,oak);timber(42,49,28,6,wood)
        R(44,54,4,4,dark);R(64,54,4,4,dark);R(42,40,28,1,light)
        P([(46,37),(54,36),(62,38),(62,43),(55,42),(46,43)],black)
        P([(47,37),(54,37),(55,41),(47,42)],linen);P([(55,38),(61,39),(61,42),(55,41)],"#f1ddba")
        R(48,39,4,1,brass);R(57,40,3,1,brass)
        R(65,41,3,3,black);L((66,40),(70,34),sil)
    elif slot==3:
        # 3x2 registrar's record cabinet with geometric shields and ledgers.
        shadow(32,54,48,7);timber(33,14,46,42,wood)
        timber(32,12,48,5,oak);R(33,12,46,1,light)
        for x in (36,58):
            timber(x,19,18,30,dark);R(x+2,21,14,10,"#493832");R(x+2,34,14,11,"#493832")
            for i,c in enumerate((blueD,redD,"#77644a",wood)):
                R(x+2+i*3,22,2,8,c);R(x+2+i*3,22,2,1,light)
            for i in range(2):scroll(x+3+i*7,37)
            R(x+1,32,16,2,light)
        crest(44,4,blue,blueD);crest(58,4,red,redD)
        R(35,52,42,5,dark);R(36,52,40,1,light)
        R(35,56,4,2,black);R(73,56,4,2,black)
    elif slot==4:
        # 2x1 equipment chest; storage decor, no simulated equipment claims.
        shadow(40,54,32,5);P([(42,37),(70,37),(71,41),(71,55),(69,58),(43,58),(40,55),(40,41)],black)
        R(42,42,28,14,wood);R(42,39,28,5,redD);R(43,39,26,1,red)
        R(43,45,26,1,light);R(43,53,26,1,dark)
        for x in [46,65]:
            R(x,39,3,17,dark);R(x+1,39,1,17,brass);R(x,41,3,1,gold);R(x,53,3,1,gold)
        R(54,44,5,6,black);R(55,45,3,4,gold);R(56,46,1,2,dark)
    elif slot==5:
        # 2x1 waiting bench, not counted as one of the marked floor positions.
        shadow(40,53,32,5);timber(40,34,32,12,wood);R(42,37,28,7,redD)
        R(43,37,26,1,red);R(44,40,24,2,red)
        timber(40,46,32,7,oak);R(42,46,28,1,light)
        R(43,52,4,6,dark);R(65,52,4,6,dark);R(46,55,20,1,wood)
    atlas.alpha_composite(im,((slot%3)*112,(slot//3)*64))

for slot in range(6):make(slot)
out=Path(sys.argv[1])
atlas.save(out,optimize=True)
