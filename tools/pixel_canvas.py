"""Small original sprite workshop. Run regenerate_art.py to recreate text SVG atlases."""
from collections import defaultdict
from pathlib import Path
from PIL import Image, ImageDraw

def canvas(w,h): return Image.new("RGBA",(w,h))
def draw(im): return ImageDraw.Draw(im)
def rect(d,x0,y0,x1,y1,color): d.rectangle((x0,y0,x1,y1), fill=color)
def poly(d,points,color): d.polygon(points, fill=color)
def line(d,points,color,width=1): d.line(points, fill=color,width=width)
def ellipse(d,box,color): d.ellipse(box,fill=color)

def svg(im,path):
    """Integer pixel spans with no binary dependencies or antialiasing."""
    w,h=im.size
    colors=defaultdict(list)
    for y in range(h):
        x=0
        while x<w:
            c=im.getpixel((x,y));j=x+1
            while j<w and im.getpixel((j,y))==c:j+=1
            if c[3]:colors[c].append(f"M{x} {y}h{j-x}v1h-{j-x}z")
            x=j
    parts=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{w}" height="{h}" viewBox="0 0 {w} {h}" shape-rendering="crispEdges">']
    for (r,g,b,a),p in colors.items():
        fill=f'#{r:02x}{g:02x}{b:02x}'
        alpha=f' fill-opacity="{a/255:.3f}"' if a<255 else ''
        parts.append(f'<path fill="{fill}"{alpha} d="{"".join(p)}"/>')
    parts.append('</svg>')
    Path(path).write_text('\n'.join(parts)+'\n')
