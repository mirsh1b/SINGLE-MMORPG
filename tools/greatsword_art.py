"""Original fourth-class weapon, palette and hand silhouettes for existing hero masters."""
from PIL import Image, ImageDraw

def greatsword_master(warrior: Image.Image, facing: int) -> Image.Image:
    im = warrior.copy().convert("RGBA")
    # Keep the familiar world scale and authentic armor highlight palette,
    # turn the blue cloak into rust red; silver helm/metal remains neutral.
    for y in range(48):
        for x in range(40):
            r,g,b,a = im.getpixel((x,y))
            if a and b > r+22 and b > g+9 and y >= 13:
                im.putpixel((x,y),(min(255,int(b*.91+22)),int(g*.61),int(r*.72+18),a))
            if 18 <= y <= 39 and (x < 7 or x > 32):
                im.putpixel((x,y),(0,0,0,0))
    d=ImageDraw.Draw(im)
    dark="#292736"; leather="#765044"; steel="#a3aebf"; edge="#ecf1e7"; shadow="#596579"; gold="#e0b573"
    # Two-hand guard and weapon are deliberately broad and diagonal, long
    # enough to distinguish them from the shield warrior in a 40px sprite.
    if facing == 0:
        body=[(10,18),(14,16),(27,17),(31,21),(29,29),(24,34),(14,34),(9,28)]
        d.polygon(body,fill=dark);d.polygon([(12,19),(16,17),(25,18),(29,22),(25,30),(17,32),(12,27)],fill="#895750")
        d.polygon([(12,19),(17,17),(22,18),(20,27),(13,28)],fill=steel)
        d.line([(13,20),(17,18),(20,19),(18,26)],fill=edge,width=1)
        d.line([(22,20),(26,21),(25,28)],fill="#bd8c76",width=2)
        d.rectangle((15,30,25,32),fill=dark);d.rectangle((19,30,22,32),fill=gold)
    elif facing == 1:
        d.polygon([(13,16),(26,16),(31,20),(28,29),(23,33),(15,30),(11,24)],fill=dark)
        d.polygon([(15,18),(25,17),(29,21),(25,28),(17,29),(13,24)],fill="#90605a")
        d.polygon([(13,20),(19,17),(24,19),(22,25),(16,26)],fill=steel)
        d.line([(14,20),(19,18),(22,20)],fill=edge)
        d.line([(23,26),(27,24),(26,21)],fill="#5d3d45",width=2)
    else:
        d.polygon([(10,15),(29,15),(31,26),(28,37),(13,37),(9,27)],fill=dark)
        d.polygon([(12,17),(27,17),(29,26),(26,35),(15,35),(11,26)],fill="#88474c")
        d.polygon([(12,17),(16,16),(17,32),(14,34)],fill="#c87764")
        d.line([(24,18),(26,25),(23,33)],fill="#4d3140",width=2)
    # A two-handed grip with distinct crossguard / length, not a reskinned shield.
    if facing == 2:
        tip=(34,5); neck=(14,29); guard=((9,24),(19,33)); pommel=(9,35)
        blade=[(32,5),(36,4),(36,10),(19,30),(14,31),(11,28)]
        gleam=[(34,7),(34,10),(17,28),(14,29),(15,26)]
    else:
        tip=(35,6); neck=(17,29); guard=((11,24),(23,33)); pommel=(11,36)
        blade=[(32,7),(37,4),(37,10),(22,31),(17,31),(14,28)]
        gleam=[(35,7),(35,10),(20,29),(17,28)]
    d.line([neck,pommel],fill=dark,width=6)
    d.line([neck,pommel],fill=leather,width=3)
    d.ellipse((pommel[0]-2,pommel[1]-2,pommel[0]+2,pommel[1]+2),fill=dark)
    d.line([(pommel[0]-1,pommel[1]),(pommel[0]+1,pommel[1])],fill=gold,width=2)
    d.polygon(blade,fill=dark)
    d.polygon(gleam,fill=steel)
    d.line([tip,(neck[0]+1,neck[1]-2)],fill=edge,width=2)
    d.line([(tip[0]-1,tip[1]+4),(neck[0]+3,neck[1]-1)],fill=shadow,width=1)
    d.line(list(guard),fill=dark,width=5);d.line(list(guard),fill=gold,width=2)
    if facing != 2:
        # Two gloves around the grip, both inside the existing torso.
        d.rectangle((12,30,15,32),fill=dark);d.rectangle((13,29,16,31),fill=steel)
        d.rectangle((9,34,12,36),fill=dark);d.rectangle((10,33,13,35),fill=edge)
    return im
