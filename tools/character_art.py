"""Original directional chibi sprite sheets: warrior / ranger / mage × S E N W × 3 frames."""
from pixel_canvas import *

def hero(job,dir,frame):
    im=canvas(24,32);d=draw(im)
    outline="#24343c";skin="#e4b588";lit="#f8d5a5";shadow="#9b6b54"
    fabric,bright,shade=(
        ("#547b9d","#a9d8db","#365775") if job==0 else
        ("#46846b","#acd28a","#2f5b52") if job==1 else
        ("#835b9c","#c5a5d5","#563f75"))
    metal="#adbfc5";gold="#e1be73";step=(0,1,-1)[frame]
    # weighted feet: the two legs exchange stance
    if dir in (0,2):
        for x,dy in [(8,step),(14,-step)]:
            rect(d,x,23,x+3,28+dy,outline);rect(d,x+1,24,x+2,27+dy,shade)
            rect(d,x-1,28+dy,x+3,29+dy,outline);rect(d,x,28+dy,x+2,28+dy,metal)
    else:
        for x,dy in [(9,step),(13,-step)]:
            rect(d,x+dy,23,x+3+dy,29,outline);rect(d,x+dy+1,24,x+2+dy,27,shade)
            rect(d,x-1+dy,28,x+3+dy,29,outline)
    # silhouette, belt, tunic
    poly(d,[(8,15),(16,15),(19,22),(17,25),(7,25),(5,22)],outline)
    rect(d,8,16,16,23,fabric);rect(d,8,16,10,22,bright);rect(d,15,17,16,23,shade)
    rect(d,7,22,17,23,"#624a3b");rect(d,11,22,13,23,gold)
    if job==2:poly(d,[(9,23),(15,23),(17,26),(7,26)],shade)
    # arms shifted in gait, front/back readable by hands and gear
    for x,dy in [(5,-step),(18,step)]:
        rect(d,x,17+dy,x+2,22+dy,outline);rect(d,x+1,18+dy,x+1,20+dy,bright)
        rect(d,x,21+dy,x+2,23+dy,skin)
    # broad head outline and headwear
    poly(d,[(8,4),(15,4),(19,8),(19,13),(16,17),(8,17),(5,13),(5,8)],outline)
    rect(d,7,8,17,14,skin);rect(d,7,9,9,13,lit);rect(d,16,10,17,14,shadow)
    if dir==2:
        rect(d,7,7,17,15,shade);rect(d,8,8,10,14,fabric)
    else:
        if dir in (0,1):rect(d,14,10,15,11,"#263343")
        if dir in (0,3):rect(d,9,10,10,11,"#263343")
        if dir==0:rect(d,11,14,13,14,shadow)
    if job==0:
        poly(d,[(5,8),(7,4),(10,2),(15,3),(18,6),(19,9),(17,9),(16,12),(8,12),(7,9)],outline)
        poly(d,[(7,8),(8,5),(11,3),(15,4),(17,7),(17,8)],metal)
        rect(d,11,4,12,8,"#e1e9d8");rect(d,8,9,16,9,shade)
        if dir!=2:rect(d,10,10,14,11,skin);rect(d,10,10,10,11,outline);rect(d,14,10,14,11,outline)
        # sword and shield have opaque silhouettes
        sx=19 if dir!=3 else 3
        line(d,[(sx,23),(sx,13),(sx+1,11)],outline,3)
        line(d,[(sx,21),(sx,13)],"#d8e3df")
        rect(d,sx-2,21,sx+2,22,gold)
        fx=3 if sx==19 else 17
        poly(d,[(fx,17),(fx+5,17),(fx+6,21),(fx+3,25),(fx,23)],outline)
        poly(d,[(fx+1,18),(fx+4,18),(fx+5,21),(fx+3,24),(fx+1,22)],fabric)
        line(d,[(fx+3,18),(fx+3,22)],metal)
    elif job==1:
        poly(d,[(5,8),(8,4),(13,3),(18,6),(19,10),(17,9),(8,9)],outline)
        poly(d,[(7,8),(9,5),(13,4),(17,7),(17,8)],fabric)
        line(d,[(8,7),(16,7)],bright)
        poly(d,[(14,5),(17,1),(18,2),(16,6)],gold)
        bx=20 if dir!=3 else 3
        line(d,[(bx-2,13),(bx+1,16),(bx+1,22),(bx-2,26)],"#513c34",3)
        line(d,[(bx-2,13),(bx,16),(bx,22),(bx-2,26)],gold)
        line(d,[(bx-2,13),(bx-2,26)],"#ede4cc")
    else:
        poly(d,[(4,9),(9,7),(11,1),(13,0),(17,7),(20,9),(19,11),(5,11)],outline)
        poly(d,[(7,9),(10,7),(12,2),(15,7),(17,9)],fabric)
        line(d,[(8,9),(17,9)],gold);rect(d,12,3,12,4,bright)
        sx=21 if dir!=3 else 2
        line(d,[(sx,28),(sx,12)],outline,3);line(d,[(sx,27),(sx,12)],"#bd9059")
        ellipse(d,(sx-2,7,sx+2,11),outline);ellipse(d,(sx-1,8,sx+1,10),"#69e1ca")
    return im

def character_atlas():
    im=canvas(12*24,3*32)
    for j in range(3):
        for d in range(4):
            for f in range(3):im.paste(hero(j,d,f),((d*3+f)*24,j*32))
    return im
