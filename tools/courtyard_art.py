"""Reproducible seamless old courtyard stone and warm park grass, pixel scale."""
from pathlib import Path
from random import Random
from math import hypot,sin,cos,tau
from PIL import Image,ImageDraw
N=128
def make(sheet,zone):
    rand=Random(7004+zone)
    px=sheet.load()
    # Seeds on a staggered lattice, jittered rather than rectangular bricks.
    points=[]
    for j in range(16):
        for i in range(12):
            points.append(((i+.5*(j%2))*N/12+rand.uniform(-2.2,2.2),j*8+rand.uniform(-2.0,2.0),rand.randrange(-9,9)))
    for y in range(N):
        for x in range(N):
            if zone==2:
                shade=3.0*sin(tau*x/128)+3.6*cos(tau*y/128)+2*sin(tau*(x+2*y)/128)+rand.choice((-2,0,0,1,2))
                col=(107+shade,151+shade,57+shade/2)
            else:
                mx=x*12//N;my=y//8
                ds=[]
                for b in range(my-2,my+3):
                    for a in range(mx-2,mx+3):
                        sx,sy,k=points[b%16*12+a%12]; dx=(x-sx+64)%128-64;dy=(y-sy+64)%128-64
                        ds.append((hypot(dx,dy*1.3),dx,dy,k))
                ds.sort();d,dx,dy,k=ds[0];gap=ds[1][0]-d
                base=(166,157,129) if zone==0 else (165,164,143)
                if gap<.62:shade=-14+k*.3
                elif gap<1.6:shade=(12 if dx+dy<0 else -8)+k*.35
                else:shade=k*.64-dy*.27
                grain=rand.choice((-1,0,0,1))
                col=tuple(v+shade+grain for v in base)
            px[x+zone*N,y]=tuple(int(v) for v in col)
    if zone==2:
        draw=ImageDraw.Draw(sheet)
        for _ in range(430):
            x=rand.randrange(N);y=rand.randrange(N);a=x+2*N
            if x>N-4 or y>N-3:continue
            u=rand.choice(('#759d43','#5e8a39','#82a541','#789f43','#9bb954'))
            draw.line([(a,y+1),(a+1,y+1),(a+2,y)],fill=u)
            if rand.random()<.14:draw.point((a+1,y-1),fill='#abc465')
if __name__=='__main__':
    img=Image.new('RGB',(N*3,N))
    for z in range(3):make(img,z)
    img.save(Path(__file__).resolve().parents[1]/'game/art/courtyard.png',optimize=True)
