"""Generate text metrics and a single-channel font atlas. Run from the project directory."""
from PIL import Image,ImageDraw,ImageFont
from pathlib import Path
import math,sys
fonts=Path(sys.argv[1] if len(sys.argv)>1 else 'fonts')
out=Path('assets')
out.mkdir(exist_ok=True)
im=Image.new('L',(2048,1024))
d=ImageDraw.Draw(im)
d.rectangle((0,0,9,9),255)
# Analytic falloff, used by star flares and ambient light.
for i in range(256):
 for j in range(256):
  r=((i-127.5)**2+(j-127.5)**2)/127**2
  im.putpixel((i+12,j),round(255*max(0,(math.exp(-5*r)-math.exp(-5))/(1-math.exp(-5)))))
letters=''.join(chr(i) for i in [*range(32,127),*range(1040,1104),1025,1105,183,215,8212,8211,8230,8482])
x,y,h=276,1,256
with open(out/'glyphs.h','w') as f:
 print('#pragma once\nstatic const float GLYPH_SIZE[]={48,78,42,45};\nstatic const struct Glyph {unsigned short code,x,y,w,h; short left,top,advance;} glyphs[][168]={',file=f)
 for idx,(font,wt,sz) in enumerate([('onest',530,48),('unbounded',760,78),('jetbrainsmono',650,42),('onest',760,45)]):
  a=ImageFont.truetype(str(fonts/(font+'.ttf')),sz)
  a.set_variation_by_axes([wt])
  print('{',file=f)
  for c in letters:
   b=a.getbbox(c,anchor='ls')
   w,ht=b[2]-b[0]+4,b[3]-b[1]+4
   if idx==1 and c not in '0123456789 ОРБИТАПУЗСЧЁНВЫЙДКЕГЛЖМФХЦШЗЯЮЬЭЩ3D': w=ht=1
   if x+w>=2048:x=1;y+=h+2;h=0
   if ht>1:d.text((x-b[0]+2,y-b[1]+2),c,font=a,fill=255,anchor='ls')
   print('{%d,%d,%d,%d,%d,%d,%d,%d},'%(ord(c),x,y,w,ht,b[0]-2,b[1]-2,round(a.getlength(c)*64)),file=f)
   x+=w+2;h=max(h,ht)
  print('},',file=f)
 print('};',file=f)
print('Glyph atlas height',y+h)
assert y+h<1024
(out/'atlas.r8').write_bytes(im.tobytes())
im.save(out/'atlas.png',optimize=True)
# Vector geometry for the application icon mirrors the in-game mark.
ico=Image.new('RGBA',(256,256)); canvas=ImageDraw.Draw(ico)
canvas.rounded_rectangle((0,0,255,255),58,fill='#0a152b')
for i,col in enumerate(['#4564ff','#20b8ff','#53ffe1']):
 cy=165-45*i
 canvas.polygon([(128,cy-47),(226,cy),(226,cy+18),(128,cy+66),(30,cy+18),(30,cy)],fill=col)
 if i==2: canvas.polygon([(128,cy-22),(174,cy),(128,cy+23),(82,cy)],fill='#0a3752')
ico.save(out/'orbita.ico',sizes=[(16,16),(32,32),(48,48),(64,64),(128,128),(256,256)])
