"""Bake the licensed atlas artwork into a compact native terrain table.
The source is the project owner's original PNG (1672x941).
The map UI uses these same registration points; output rows are macro coordinates.
Only the emitted static table is required at runtime.
"""
from pathlib import Path
import argparse, re
import numpy as np
from PIL import Image, ImageDraw
from scipy import ndimage as nd
from scipy.spatial import Delaunay

W,H=288,192
BOXES=[(0,0,524,75),(1424,0,1672,64),(0,750,211,934),(1277,861,1672,941)]
def anchors(path):
    s=path.read_text()
    groups=[re.search(r"const "+name+r" := \[(.*?)\]",s,re.S).group(1) for name in ("WORLD_POINTS","ART_POINTS")]
    return [np.array([[float(a),float(b)] for a,b in re.findall(r"Vector2\(([\d.]+),([\d.]+)\)",g)]) for g in groups]
def transform(points,src,dst,simplices):
    result=np.zeros_like(points,dtype=float); covered=np.zeros(len(points),bool)
    for idx in simplices:
        tri=src[idx];u,v=np.linalg.solve((tri[1:]-tri[0]).T,(points-tri[0]).T)
        take=(u>=-0.00005)&(v>=-0.00005)&(u+v<=1.00005)&~covered
        result[take]=dst[idx[0]]+(dst[idx[1]]-dst[idx[0]])*u[take,None]+(dst[idx[2]]-dst[idx[0]])*v[take,None]
        covered|=take
    assert covered.all()
    return result
def rasterize(image,sr,tr,tri):
    img=np.asarray(Image.open(image).convert("RGB"),dtype=np.int16)
    assert img.shape==(941,1672,3)
    r,g,b=img.transpose(2,0,1)
    ocean=(r<29)&(g>r+19)&(b>r+22)&(g<113)&(b<126)&(g<b+14)
    # Exclude original UI panels, chart notes and moored ships from physical land.
    for x1,y1,x2,y2 in BOXES:ocean[y1:y2,x1:x2]=True
    for x,y,rx,ry in [(156,713,29,25),(639,884,30,27),(880,792,29,24)]:
        yy,xx=np.ogrid[:941,:1672];ocean[((xx-x)/rx)**2+((yy-y)/ry)**2<1]=True
    ocean=nd.binary_closing(ocean,iterations=3,border_value=1)
    comp,n=nd.label(ocean);counts=np.bincount(comp.ravel());counts[0]=0
    ocean=comp==counts.argmax()
    # Bright cyan river is the other water type; disconnected blue roof/banner
    # art is excluded by a cartographer's stroke down the watercourse.
    river=(b>g+15)&(g>r+47)&(b>103)
    main=np.array([(813,178),(829,209),(804,247),(787,264),(809,291),(817,321),(808,348),(795,368),(805,394),(815,416),(812,448),(811,477),(812,500),(810,526),(796,548),(779,564),(781,584),(791,607),(783,627),(763,647),(750,663),(743,683),(737,702),(745,725),(759,738),(774,747),(795,756),(806,761)],float)
    yy,xx=np.ogrid[:941,:1672];corridor=np.zeros((941,1672),bool)
    for u,v in zip(main,main[1:]):
        for t in np.linspace(0,1,max(2,int(np.linalg.norm(v-u)))):
            x,y=u+(v-u)*t;corridor|=(xx-x)**2+(yy-y)**2 < 27**2
    river&=corridor
    river=nd.binary_closing(river,iterations=3)
    arr=np.zeros((H,W),np.uint8)
    ys,xs=np.mgrid[:H,:W]; ps=np.stack([xs.ravel()+.5,ys.ravel()+.5],axis=1)
    # Filter out sub-cell dust while retaining wide straits/small islets.
    xy=transform(ps,sr,tr,tri).round().astype(int)
    ix,iy=xy.T
    sea=nd.uniform_filter(ocean.astype(float),5)[iy,ix]>.46
    wet=nd.uniform_filter(river.astype(float),4)[iy,ix]>.37
    arr.flat[sea]=1;arr.flat[wet&~sea]=2
    # Main river must remain a genuine continuous barrier, including the
    # printed city/region lettering over its centerline.
    native=transform(main,tr,sr,tri)
    for a,b in zip(native,native[1:]):
        for t in np.linspace(0,1,max(2,int(np.linalg.norm(b-a))*4)):
            x,y=a+(b-a)*t
            radius=1.30 if y<75 else 1.65
            mask=(xs+.5-x)**2+(ys+.5-y)**2 <= radius**2
            arr[mask&(arr!=1)]=2
    # Follow the east fork of the river delta into the inlet as well.
    east=transform(np.array([(768,649),(777,670),(777,682),(788,695),(797,710),(805,717)],float),tr,sr,tri)
    for u,v in zip(east,east[1:]):
        for t in np.linspace(0,1,max(2,int(np.linalg.norm(v-u))*3)):
            x,y=u+(v-u)*t
            arr[((xs+.5-x)**2+(ys+.5-y)**2<1.10**2)&(arr!=1)]=2
    # Three river crossings: narrow playable bridges, not strips of dry land.
    for y in (63,96,136):
        hit=(np.abs(ys-y)<=1)&(arr==2)
        arr[hit]=3
    # A single authored physical connector across the shortest *southern*
    # volcanic strait. Preserve ocean everywhere else; shortest cardinal
    # crossing can be navigated from the new coastal road without a portal.
    for t in np.linspace(0,1,50):
        x,y=np.array([221.5,70.5])*(1-t)+np.array([225.5,62.5])*t
        arr[((xs+.5-x)**2+(ys+.5-y)**2<=1.50**2)&(arr==1)]=3
    # Extents of cartographic regions are in SHEET pixels; unlike native
    # rectangles they follow the illustrated snowline, steppe and dunes.
    painting=Image.new('L',(1672,941),0); brush=ImageDraw.Draw(painting)
    brush.polygon([(820,0),(1672,0),(1672,941),(752,941),(782,672),(788,641),(816,612),(780,578),(812,530),(808,490),(816,424),(811,364),(796,342),(828,305),(794,258),(822,221)],fill=2)
    brush.polygon([(738,941),(795,697),(875,662),(977,634),(1024,604),(1112,593),(1234,555),(1320,513),(1391,481),(1495,463),(1672,437),(1672,941)],fill=3)
    brush.polygon([(0,0),(1290,0),(1261,121),(1205,138),(1166,176),(1110,184),(1040,218),(996,214),(956,239),(901,216),(854,228),(810,190),(755,179),(700,170),(647,177),(594,162),(550,174),(488,170),(428,190),(350,203),(285,209),(241,196),(218,215),(161,207),(103,185),(37,176),(0,144)],fill=1)
    zone=np.asarray(painting)[iy,ix].reshape(H,W).copy()
    # Volcanic archipelago is identified by its real water-separated land
    # components, never by a rectangular biome painted on the mainland.
    cc,n=nd.label(arr!=1)  # temporary; use pre-causeway sea to separate the island.
    land=~sea.reshape(H,W)
    cc,n=nd.label(land)
    mainland=cc[96,105]
    for j in range(1,n+1):
        cy,cx=np.where(cc==j)
        if j!=mainland and cx.mean()>185 and cy.mean()<73:zone[cc==j]=4
    return arr,zone

def main():
    parser=argparse.ArgumentParser()
    parser.add_argument("art",type=Path);parser.add_argument("chart",type=Path);parser.add_argument("output",type=Path)
    opt=parser.parse_args()
    w,a=anchors(opt.chart)
    tri=Delaunay(w).simplices
    mask,zone=rasterize(opt.art,w,a,tri)
    # One native byte per macrocell: land letters are biomes, uppercase
    # letters are physical river/sea crossings, and ~ is ship-only sea.
    ink=np.array(list('gnfdv'))
    encoded=ink[zone]
    encoded[mask==1]='~';encoded[mask==2]='r';encoded[mask==3]='+'
    with opt.output.open('w') as f:
        f.write('// Baked 288x192 from the world atlas; see tools/bake_coast.py.\n')
        for row in encoded: f.write('"'+''.join(row)+'",\n')
    print("macro table:",dict(zip(*np.unique(encoded,return_counts=True))))
    raw=nd.label(mask==0)[0];cross=nd.label((mask==0)|(mask==3))[0]
    assert raw[47,219]!=raw[96,105] and cross[47,219]==cross[96,105]
    assert zone[47,219]==zone[57,235]==4 and zone[139,218]==3 and zone[34,133]==1
    assert mask[96,144]==3
if __name__=="__main__":main()
