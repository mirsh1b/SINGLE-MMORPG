"""Pack the nine original, palette-locked master poses into Godot's 12x3 walk sheet."""
from pathlib import Path
import json
from PIL import Image, ImageDraw, ImageOps
from greatsword_art import greatsword_master

ROOT = Path(__file__).resolve().parents[1]
# Pixel anchors are relative to a 40x48 cell. The shapes isolate the lower
# boot anatomy without displacing the cape hem, scabbard, staff, or bow.
W, H, FOOT = 40, 48, 45
JOBS = ["warrior", "ranger", "mage", "greatsword"]
DIRS = ["south", "east", "north", "west"]
# Rectangles for the two front/rear boots (left end exclusive of weapon tips).
BOOTS = {
    (0,0): ((11,19),(21,29),38), (0,2): ((10,18),(21,29),40),
    (1,0): ((12,20),(22,30),38), (1,2): ((11,19),(21,29),40),
    (2,0): ((13,20),(22,29),41), (2,2): ((11,19),(21,29),41),
    (3,0): ((11,19),(21,29),38), (3,2): ((10,18),(21,29),40),
}
SIDE = [(13,21,39),(14,23,39),(15,23,41),(13,21,39)]

def foot_shape(image, start, end, top):
    """Integer-pixel boot with a narrower cuff; keep alpha and the original highlights."""
    foot = Image.new("RGBA", (W,H))
    xy = [(start+1,top),(end-1,top),(end,top+2),(end+1,FOOT),(start-1,FOOT),(start,top+2)]
    mask = Image.new("L", (W,H));ImageDraw.Draw(mask).polygon(xy,fill=255)
    foot.paste(image,(0,0),mask)
    return foot

def pose(master, job, direction, phase):
    if direction == 3:
        return ImageOps.mirror(pose(ImageOps.mirror(master),job,1,phase))
    if not phase:
        return master.copy()
    sign = 1 if phase==1 else -1
    skin = master.copy()
    if direction == 1:
        a,b,top=SIDE[job]
        near=foot_shape(master,a,b,top)
        skin.paste((0,0,0,0),(0,0,W,H),near.getchannel('A'))
        shadow=near.point(lambda c: c if c==0 else c)
        r,g,bl,alpha=shadow.split()
        shadow=Image.merge("RGBA", (r.point(lambda v: int(v*.58)),g.point(lambda v: int(v*.63)),
                                    bl.point(lambda v: int(v*.72)),alpha))
        result=Image.new("RGBA",(W,H))
        place_leg(result,shadow,top,-sign*4,-1 if sign<0 else 0)
        result.alpha_composite(skin,(0,-1))
        place_leg(result,near,top,sign*4,0 if sign<0 else -1)
        return result
    left,right,top=BOOTS[job,direction]
    # The upper row of every cuff overlaps the tunic, avoiding blank seams
    # when compression raises the farther boot above its idle silhouette.
    pieces=[foot_shape(master,*part,top) for part in (left,right)]
    for p in pieces:skin.paste((0,0,0,0),(0,0,W,H),p.getchannel("A"))
    result=Image.new("RGBA",(W,H))
    result.alpha_composite(skin,(0,-1))
    for k,p in enumerate(pieces):
        s=sign if k==0 else -sign
        place_leg(result,p,top,0 if s==1 else (-1 if k==0 else 1),1 if s==1 else -2)
    return result

def place_leg(dst, src, top, sx, sy):
    height=FOOT-top+1
    box=src.crop((0,top,W,FOOT+1)).resize((W,height+sy+1),Image.Resampling.NEAREST)
    for i in range(box.height):
        dx=round(sx*i/max(1,box.height-1))
        line=box.crop((0,i,W,i+1))
        dst.alpha_composite(line,(dx,top+i-1))

def generate():
    src=Image.open(ROOT/"source/hero_masters.png").convert("RGBA")
    assert src.size==(120,144)
    atlas=Image.new("RGBA",(12*W,4*H))
    for j in range(4):
        for d in range(4):
            sx=min(d,2) if d!=3 else 1
            base=src.crop((sx*W,j*H,(sx+1)*W,(j+1)*H)) if j<3 else greatsword_master(src.crop((sx*W,0,(sx+1)*W,H)),sx)
            if d==3:base=ImageOps.mirror(base)
            phases=[]
            for f in range(3):
                out=pose(base,j,d,f)
                assert out.getbbox() and set(out.getchannel("A").getdata())=={0,255}
                assert out.getbbox()[3] <= H and out.getbbox()[0]>=1
                phases.append(out.tobytes())
                atlas.paste(out,((d*3+f)*W,j*H))
            assert len(set(phases))==3
    d=ROOT/"game/art";d.mkdir(parents=True,exist_ok=True)
    atlas.save(d/"guild_heroes.png",optimize=True)
    schema={"image":"guild_heroes.png","cell":[W,H],"feet":[20,45],"rows":JOBS,
            "directions":DIRS,"phases":["idle","step_left","step_right"],
            "columns":"3 * direction_index + phase_index","filter":"nearest","alpha":"cutout"}
    (d/"guild_heroes.json").write_text(json.dumps(schema,indent=2)+"\n")
    return atlas

if __name__=="__main__":
    a=generate()
    print(f"{a.width}x{a.height}; 4 classes x 4 directions x 3 distinct movement frames verified")
