"""Original 32×32 class icons. Only art; mechanics remain native catalog."""
from PIL import Image,ImageDraw
from pathlib import Path
import math,json
ROOT=Path(__file__).resolve().parents[2]
O="#192938";M=["#527184","#a9c1c6","#f5eace"];G=["#7e5439","#e1a653","#fff0aa"]
def im():return Image.new("RGBA",(32,32))
def draw(i):return ImageDraw.Draw(i)
def poly(d,p,c):d.polygon(p,fill=c)
def line(d,p,c,w=1):d.line(p,fill=c,width=w)
def rect(d,b,c):d.rectangle(b,fill=c)
def oval(d,b,c):d.ellipse(b,fill=c)
def sparkle(d,x,y,c):
 line(d,[(x-3,y),(x+3,y)],c);line(d,[(x,y-4),(x,y+4)],c)
def sword(d):
 poly(d,[(5,24),(9,20),(11,18),(26,3),(29,2),(27,8),(14,22),(11,23),(13,26),(8,29),(5,27)],O)
 poly(d,[(12,18),(26,5),(27,4),(25,9),(14,21)],M[1]);line(d,[(13,18),(26,4)],M[2],2)
 line(d,[(7,25),(11,28)],G[0],3);line(d,[(8,20),(15,26)],G[1],3)
def shield(d,x=5,y=3,color="#4b9fc5"):
 poly(d,[(x,y+3),(x+11,y),(x+22,y+3),(x+22,y+16),(x+17,y+23),(x+11,y+27),(x+5,y+23),(x,y+16)],O)
 poly(d,[(x+2,y+4),(x+11,y+2),(x+20,y+4),(x+20,y+15),(x+16,y+21),(x+11,y+24),(x+6,y+21),(x+2,y+15)],M[0])
 poly(d,[(x+4,y+6),(x+11,y+4),(x+18,y+6),(x+18,y+15),(x+11,y+22),(x+4,y+15)],color)
 line(d,[(x+2,y+4),(x+11,y+2),(x+20,y+4)],M[2]);line(d,[(x+11,y+6),(x+11,y+17)],G[2],3);line(d,[(x+6,y+11),(x+16,y+11)],G[2],2)
def arrow(d,x0=4,y0=27,x1=27,y1=4,color="#85c9ed"):
 line(d,[(x0,y0),(x1,y1)],O,5);line(d,[(x0,y0),(x1,y1)],color,2)
 poly(d,[(x1-7,y1+1),(x1,y1),(x1-1,y1+7)],O);poly(d,[(x1-5,y1+2),(x1-1,y1+1),(x1-2,y1+5)],M[2])
 poly(d,[(x0-1,y0+1),(x0-3,y0-4),(x0+7,y0-8),(x0+5,y0-2)],color);line(d,[(x0,y0-1),(x0+6,y0-7)],M[2])
def crosshair(d,c):
 oval(d,(5,5,27,27),O);oval(d,(7,7,25,25),c);oval(d,(9,9,23,23),O);oval(d,(11,11,21,21),(0,0,0,0))
 for x,y,xx,yy in [(16,2,16,12),(16,20,16,30),(2,16,12,16),(20,16,30,16)]:
  line(d,[(x,y),(xx,yy)],O,4);line(d,[(x,y),(xx,yy)],c,2)
 oval(d,(14,14,18,18),G[2])
def core(i):
 g=draw(i)
 oval(g,(6,6,26,26),"#693f44");oval(g,(8,8,24,24),"#c75e3e")
 for p in [[(16,3),(20,11),(27,9),(25,18),(29,22),(19,29),(9,26),(3,20),(10,13),(9,6),(15,11)]]:
  poly(g,p,"#e87e3f")
 poly(g,[(16,8),(20,16),(24,17),(19,24),(10,23),(8,18),(14,13)],"#f9bf5b")
 oval(g,(13,14,19,21),"#fff0ad")
 for x,y in [(4,9),(28,5),(28,26)]:sparkle(g,x,y,"#fbd17b")
def crystal(d,x,y,c="#7bc9ea"):
 poly(d,[(x,y-6),(x+5,y),(x+3,y+7),(x-4,y+7),(x-5,y)],O)
 poly(d,[(x,y-4),(x+3,y),(x+2,y+5),(x-3,y+5),(x-4,y)],c)
 poly(d,[(x,y-4),(x,y+2),(x-4,y)],"#e5f1e4");line(d,[(x,y+2),(x+2,y+5)],"#4e9ec8")
def render(n):
 i=im();g=draw(i)
 if n==0:
  line(g,[(2,16),(2,10),(10,4),(20,2)],"#b85041",4);line(g,[(3,15),(4,10),(12,4)],"#f6ac61",2);sword(g)
 elif n==1:shield(g)
 elif n==2:
  poly(g,[(3,14),(12,10),(25,3),(29,8),(29,19),(25,23),(13,18),(7,22),(3,18)],O)
  poly(g,[(5,15),(13,12),(25,5),(27,9),(27,18),(25,21),(13,16),(7,19)],G[1])
  line(g,[(13,12),(25,5),(27,9)],G[2],2);rect(g,(6,18,10,26),G[0]);sparkle(g,27,27,"#f9d487")
 elif n==3:
  shield(g,2,2,"#b86b52");sparkle(g,27,7,"#ffdd8a");sparkle(g,26,23,"#f5c46b");line(g,[(21,16),(30,14)],"#f49d67",3)
 elif n==4:arrow(g)
 elif n==5:
  arrow(g,4,26,27,4,"#9ed082")
  for x,y in [(11,22),(13,26),(20,17)]:
   line(g,[(x-3,y-3),(x,y),(x+4,y-2)],"#43845e",3);line(g,[(x-3,y-3),(x,y)],"#b6dc8f")
 elif n==6:crosshair(g,"#f28a64")
 elif n==7:
  arrow(g,4,27,15,16,"#edcb78");arrow(g,19,12,28,3,"#edcb78")
  sparkle(g,17,14,"#fff0a1");line(g,[(10,5),(6,2)],"#f8c56d",2)
 elif n==8:core(i)
 elif n==9:
  oval(g,(3,3,29,29),"#315b69");oval(g,(5,5,27,27),"#8cdaea");oval(g,(7,7,25,25),(0,0,0,0));shield(g,6,5,"#68bdc8")
 elif n==10:
  oval(g,(3,3,29,29),"#427652");oval(g,(5,5,27,27),"#81bd73");oval(g,(7,7,25,25),"#39735d")
  rect(g,(13,8,19,24),O);rect(g,(8,13,24,19),O);rect(g,(14,9,18,23),"#c9eead");rect(g,(9,14,23,18),"#f0f5c8");sparkle(g,4,4,G[2])
 else:
  crystal(g,9,14);crystal(g,20,12);crystal(g,19,24,"#a4d6e5");sparkle(g,6,26,"#d4f1ef");sparkle(g,27,16,"#d4f1ef")
 return i
def main():
 atlas=Image.new("RGBA",(128,96));ids=[]
 for n in range(12):
  i=render(n);assert i.getbbox() and i.getchannel("A").getextrema()==(0,255)
  part=i.crop(i.getbbox())
  if part.width>30 or part.height>30:
   scale=min(30/part.width,30/part.height);part=part.resize((round(part.width*scale),round(part.height*scale)),Image.Resampling.NEAREST)
  padded=im();padded.paste(part,((32-part.width)//2,(32-part.height)//2));assert padded.getbbox()[0]>=1 and padded.getbbox()[2]<=31
  atlas.paste(padded,(n%4*32,n//4*32));ids.append((n//4+1)*100+n%4+1)
 out=ROOT/"game/art/combat";atlas.save(out/"abilities.png",optimize=True);(out/"abilities.json").write_text(json.dumps({"cell":[32,32],"columns":4,"ids":ids},indent=2)+"\n")
 print("12 original skill icons, stable IDs",ids)
if __name__=="__main__":main()
