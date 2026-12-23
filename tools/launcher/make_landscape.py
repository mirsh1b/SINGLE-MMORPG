"""Original hand-authored pixel landscape for the launcher, generated deterministically.
Requires Pillow only to regenerate artwork; the actual launcher embeds a text SVG with the lossless pixel image.
"""
from pathlib import Path
import math
import base64
import io
import random
from PIL import Image, ImageDraw

W, H = 480, 252
rng = random.Random(2179)
im = Image.new('RGB', (W, H))
d = ImageDraw.Draw(im)

def poly(points, color): d.polygon(points, fill=color)
def box(x, y, w, h, color): d.rectangle((x, y, x + w - 1, y + h - 1), fill=color)
def pts(values, color):
    for x, y in values: d.point((x, y), fill=color)

def mix(a, b, t): return tuple(round(x+(y-x)*t) for x,y in zip(a,b))
for y in range(H):
    c=mix((24,52,66),(239,186,112),min(y/145,1))
    d.line((0,y,W-1,y),fill=c)
# Sun and horizontal strips in a staggered pixel-disc silhouette.
for y in range(19,111):
    half=int(math.sqrt(max(0,46**2-(y-65)**2))//2)*2
    if half: box(337-half,y,half*2,1,(255,213,142) if y<58 else (243,180,111))
for x,y,w in [(47,37,42),(230,26,38),(375,47,63),(265,76,45),(21,70,82),(113,28,21)]:
    box(x,y,w,2,'#ac9786');box(x+7,y-2,w-17,2,'#d7ad91');box(x-8,y+2,w//2,1,'#8e8990')
# Distant geological silhouettes, with subdued cool shadows and stepped snow.
peaks=[(-25,150,51,61,119,145),(45,160,119,76,180,152),(131,156,200,40,246,153),(196,155,278,67,326,150),(271,158,342,36,397,155),(348,156,417,66,489,150)]
for i,(l,base,x,y,r,b2) in enumerate(peaks):
    poly([(l,base),(x-28,y+42),(x-18,y+28),(x-9,y+16),(x,y),(x+15,y+21),(x+26,y+43),(r,b2)], '#647b80')
    poly([(x,y),(x+15,y+21),(x+26,y+43),(r,b2),(x+5,base),(x+9,y+57),(x-4,y+41)], '#415b69')
    poly([(x-22,y+35),(x-18,y+28),(x-9,y+16),(x,y),(x+15,y+21),(x+25,y+42),(x+7,y+35),(x+3,y+42),(x-7,y+29),(x-16,y+39)],'#c4c6b0')
    poly([(x,y),(x+15,y+21),(x+25,y+42),(x+7,y+35),(x+3,y+42)], '#99aaa6')
# Terraced valley. Flat shaded land patches establish a winding river route.
poly([(0,105),(57,118),(105,103),(156,114),(216,101),(290,119),(321,102),(396,107),(479,122),(479,251),(0,251)],'#446d5b')
poly([(0,128),(77,115),(111,135),(154,125),(218,119),(240,132),(286,123),(336,121),(399,135),(480,120),(480,252),(0,252)],'#376354')
poly([(0,154),(78,145),(128,163),(206,141),(264,153),(329,142),(414,139),(479,159),(479,252),(0,252)],'#527f53')
poly([(0,186),(99,171),(178,194),(226,174),(310,186),(393,175),(479,174),(479,252),(0,252)],'#3c714e')
poly([(0,213),(72,198),(126,221),(175,213),(220,229),(295,213),(348,207),(411,217),(479,201),(479,252),(0,252)],'#285748')
river=[(376,109),(373,121),(360,131),(327,141),(301,150),(302,160),(344,171),(354,180),(330,194),(288,211),(279,225),(311,251),(233,251),(222,231),(240,210),(283,192),(299,181),(265,171),(262,159),(282,147),(336,131),(356,120),(367,109)]
poly(river,'#b3a56a');poly([(373,109),(370,121),(356,131),(322,142),(296,150),(295,159),(338,172),(348,180),(325,191),(281,211),(271,225),(302,251),(245,251),(231,231),(247,212),(290,193),(308,181),(274,171),(269,159),(289,147),(342,131),(360,119),(368,109)],'#307b88')
poly([(370,121),(353,134),(307,149),(290,159),(321,170),(343,180),(310,194),(268,212),(253,231),(268,251),(245,251),(231,231),(247,212),(290,193),(308,181),(274,171),(269,159),(289,147),(342,131),(360,119)],'#52b9ae')
for x,y,w in [(288,161,9),(312,177,20),(278,210,12),(253,232,18),(264,243,29),(319,187,13),(333,175,8),(315,145,10),(360,125,5),(279,218,8)]:
    box(x,y,w,1,'#9bdbbe');box(x+2,y+2,max(w-4,2),1,'#60aab0')
# Grass flecks and stone clusters, clipped to their actual terrain.
for _ in range(2300):
    x=rng.randrange(W);y=rng.randrange(106,H)
    rgb=im.getpixel((x,y));
    if rgb in [(68,109,91),(55,99,84),(82,127,83),(60,113,78),(40,87,72)]:
        c=mix(rgb,(138,157,86),rng.uniform(.12,.45)) if rng.random()<.6 else mix(rgb,(20,54,49),.25)
        box(x,y,rng.choice([1,1,2]),1,c)
# Road curves into a fortress and settlement.
poly([(412,151),(424,157),(439,175),(445,199),(479,216),(479,227),(438,209),(429,190),(415,174),(393,165),(381,159),(351,152),(345,145),(393,151)],'#b09762')
poly([(406,152),(418,160),(434,177),(441,203),(479,221),(479,224),(440,207),(429,182),(412,165),(384,157),(347,147)],'#d6b77c')
# Stone bridge.
poly([(256,154),(301,154),(313,161),(316,166),(272,169),(265,165)],'#4c5254')
poly([(257,151),(299,151),(311,158),(311,163),(270,166),(261,161)],'#9b977e')
for x in range(263,304,6):box(x,154,2,7,'#c7baa0')
for x,y in [(256,148),(267,159),(300,148),(312,158)]:
    box(x,y,5,8,'#5e6260');box(x-1,y-2,7,3,'#d0c5a6')
# Castle and slate-shingle roofs: each tower has a consistent front/side.
def tower(x,y,w,h,roof=False):
    box(x,y,w,h,'#b7b49c');box(x+w-4,y,4,h,'#858d83');box(x,y+h-3,w,3,'#777e75')
    for j in range(3,h-1,4):
        box(x,y+j,w-4,1,'#9d9e8d')
        box(x+((j*3)%(w-7))+2,y+j+1,1,2,'#939688')
    for j in range(x,x+w,6):box(j,y-3,4,4,'#c6c6af')
    box(x+w//2-2,y+5,3,7,'#364c55');box(x+w//2-2,y+5,1,6,'#a8b7a4')
    if roof:
        poly([(x-3,y-2),(x+w//2,y-19),(x+w+3,y-2)],'#264e62');poly([(x+w//2,y-19),(x+w+3,y-2),(x+w//2+2,y-2)],'#19384b')
        box(x+w//2,y-27,1,9,'#d6b77c');poly([(x+w//2+1,y-27),(x+w//2+11,y-26),(x+w//2+7,y-22),(x+w//2+1,y-22)],'#d46b56')
box(401,111,37,29,'#c8c0a3');box(435,111,7,29,'#8c9482')
for j in range(405,442,5):box(j,108,3,4,'#cfc4a5')
tower(396,100,16,43,True);tower(429,92,16,50,True);tower(414,84,17,37,True)
box(400,137,45,5,'#8a8e7c');box(417,126,9,15,'#354343');box(419,124,5,2,'#354343')
for x in [404,434]:box(x,112,5,16,'#d46b56');box(x+1,114,3,4,'#e8c477')
# Village, each roof ridge and timber face individually lit.
def house(x,y,w,h,roof):
    box(x,y,w,h,'#d8c29a');box(x+w-4,y,4,h,'#9b956f');poly([(x-3,y),(x+w//2,y-11),(x+w+4,y)],roof);box(x-2,y,w+5,2,'#363e3f')
    box(x+w//2-2,y+h-7,4,7,'#5c4a3c');box(x+3,y+3,4,4,'#ffd289');box(x+3,y+5,4,1,'#81634d')
for x,y,w,h in [(367,153,16,11),(389,174,16,12),(449,171,17,12),(463,187,13,9),(351,145,13,10),(368,180,13,10)]: house(x,y,w,h,rng.choice(['#376976','#b76352','#315768']))
# Fir trees, use a small pixel sprite family with shadow and staggered highlights.
def fir(x,y,h):
    w=max(4,h//3);box(x-1,y-h//7,3,h//7+1,'#655940')
    for j in range(3):
        top=y-h+j*h//5;bottom=top+h//2
        poly([(x,top),(x-w+j-1,bottom),(x+w-j+1,bottom)],'#214f4b')
        poly([(x,top),(x-w+j-1,bottom),(x,bottom-3)],'#347764')
        box(x-w+j+1,bottom-2,4,1,'#72a16a')
    box(x,y-2,2,3,'#3b5b40')
def broadleaf(x,y,h):
    box(x-1,y-h//2,3,h//2+1,'#665742');w=h//3
    for dx,dy,k in [(-w,-h//2,w),(w,-h//2,w),(0,-h*3//4,w+2)]:
        d.ellipse((x+dx-k,y+dy-k,x+dx+k,y+dy+k),fill='#355e48');d.rectangle((x+dx-k,y+dy-3,x+dx+k-2,y+dy+1),fill='#56885a')
# Wild trees in depth order; avoid the river, keep clear architectural silhouettes.
forest=[]
for _ in range(235):
    x=rng.randrange(0,W);y=rng.randrange(113,H)
    if (139<x<350 and y<175) or (345<x<470 and y<200) or (215<x<352 and y>184):continue
    if im.getpixel((x,y)) in [(48,123,136),(82,185,174),(155,219,190),(179,165,106)]:continue
    h=max(7,int(9+(y-110)*.12+rng.randrange(-3,6)));forest.append((y,x,h))
for y,x,h in sorted(forest):
    (fir if rng.random()<.83 else broadleaf)(x,y,h)
# Foreground variations: mossy rocks and warm lanterns on stone pedestals.
for x,y,w in [(365,232,12),(331,225,9),(393,211,8),(76,199,8),(453,245,14)]:
    poly([(x-w,y),(x-w+2,y-5),(x+3,y-7),(x+w,y-2),(x+w-1,y+1)],'#647871');box(x-2,y-5,6,2,'#b4b99e');box(x-w,y-1,w,1,'#729367')
for x,y in [(316,163),(397,182),(467,218)]:
    box(x,y-7,2,7,'#54514a');box(x-1,y-10,4,3,'#ffcb71');box(x,y-11,2,2,'#fff2b0')
# A few tiny fireflies in the blue dusk forest.
for _ in range(52):
    x=rng.randrange(16,W-16);y=rng.randrange(155,H-12)
    if rng.random()<.45:box(x,y,1,1,'#b7d88e')
# Only this original asset is emitted, never the owner's reference picture.
output=Path(__file__).resolve().parents[2]/'launcher'/'ui'/'landscape.svg'
buf=io.BytesIO();im.save(buf,format='PNG',optimize=True)
encoded=base64.b64encode(buf.getvalue()).decode('ascii')
output.write_text(f'<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" width="{W}" height="{H}" viewBox="0 0 {W} {H}"><image width="{W}" height="{H}" image-rendering="pixelated" xlink:href="data:image/png;base64,{encoded}"/></svg>\n',encoding='utf-8')
