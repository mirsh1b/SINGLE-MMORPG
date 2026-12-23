"""Small repeatable pixel-language kit for the real Wolf crossing."""
from pathlib import Path
from random import Random
from math import sin,cos,tau
from PIL import Image,ImageDraw
OUT=Path(__file__).resolve().parents[1]/'game/art'
def ground():
    n=128;im=Image.new('RGB',(n*2,n));d=ImageDraw.Draw(im);rng=Random(513)
    for y in range(n):
        for x in range(n):
            col=x//8; seam=(y+(col%3)*15)%43
            k=8*sin(tau*(col%16)/16)+3*sin(tau*(x+y*.05)/8)
            shade=k+(-21 if x%8==0 else 8 if x%8==1 else 0)+(-15 if seam==0 else 0)+rng.randrange(-3,4)
            d.point((x,y),fill=tuple(int(v+shade) for v in (160,110,66)))
            surf=5*sin(tau*(y/32+.063*cos(tau*x/64)))+3*cos(tau*(x/128+y/64))
            d.point((n+x,y),fill=(int(30+surf),int(124+surf),int(160+surf)))
    for i in range(130):
        x=rng.randrange(1,n-1);y=rng.randrange(n-8)
        d.line([(x,y),(x,y+rng.randrange(2,8))],fill=rng.choice(('#b2814e','#a37849','#ce9c60','#92663e')))
    for x in range(3,n,8):
        for y in range((x//8%3)*14,n,43):
            d.point((x,y),fill='#684d39');d.point((x+1,y+1),fill='#c1935b')
    for _ in range(175):
        x=rng.randrange(n+1,n*2-10);y=rng.randrange(n-2);k=rng.randrange(2,9)
        color=rng.choice(('#3d9eba','#5ab2cb','#2583a3','#55adc3','#2c88a5'))
        d.line([(x,y+1),(x+2,y),(x+k,y)],fill=color)
    im.save(OUT/'river_deck.png',optimize=True)
def fittings():
    im=Image.new('RGBA',(4*40,56))
    for k in range(4):
        t=Image.new('RGBA',(40,56));d=ImageDraw.Draw(t)
        def poly(pts,c):d.polygon(pts,fill=c)
        def rect(p,c):d.rectangle(p,fill=c)
        def line(p,c,w=1):d.line(p,fill=c,width=w)
        d.ellipse((6,46,36,53),fill='#20344176')
        # Broad stone foot, layered cap and ashlar shaft.
        poly([(9,45),(14,41),(27,41),(32,45),(31,48),(10,48)],'#423f39')
        rect((10,44,31,46),'#777462');rect((13,32,28,44),'#9d9681');rect((25,32,28,44),'#696959')
        for y in (35,39,43):
            line([(13,y),(28,y)],'#727263');line([(14,y-1),(24,y-1)],'#bbb098')
            line([(18+y%3,y),(18+y%3,y+3)],'#898777')
        rect((11,28,30,31),'#44453e');rect((12,28,29,30),'#a6a18a')
        line([(14,26),(28,26),(30,28),(11,28),(14,26)],'#e5d7ac')
        if k<2:
            line([(20,28),(20,4)],'#513b2c',3);line([(19,27),(19,4)],'#c6a674')
            poly([(17,5),(20,1),(23,5),(20,7)],'#f1bf63')
            col=('#336fa2','#93443d')[k];glow=('#5a98bf','#ca6553')[k]
            poly([(21,7),(27,8),(36,7),(34,21),(29,19),(23,21),(21,19)],'#383c3b')
            poly([(22,8),(28,10),(35,8),(33,19),(29,17),(24,19),(22,18)],col)
            line([(23,9),(28,10),(33,9)],glow)
            line([(27,12),(30,16)],'#f1d997',2);line([(30,12),(27,16)],'#e3d3a6')
        elif k==2:
            rect((19,16,22,27),'#514237');rect((20,16,20,27),'#c9a26c')
            poly([(14,17),(16,10),(25,10),(28,17),(25,21),(17,21)],'#584433')
            poly([(17,11),(24,11),(26,16),(24,19),(17,19),(16,16)],'#efaf49')
            rect((19,12,22,17),'#ffe5a0');line([(20,10),(20,19)],'#99693c')
            poly([(13,10),(20,5),(28,10)],'#6a6550');line([(15,9),(20,6),(26,9)],'#d6b370')
        else:
            rect((15,22,26,26),'#766e59');line([(14,22),(26,22)],'#e3d1a4')
        im.paste(t,(k*40,0))
    im.save(OUT/'bridge_heraldry.png',optimize=True)
if __name__=='__main__':ground();fittings()
