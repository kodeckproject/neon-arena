"""Deterministic original pixel-art hulls, no external artwork. Writes firmware and PC atlases."""
from PIL import Image,ImageDraw
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
# width, height, tread width, chassis silhouette
spec=[(26,18,4),(30,24,5),(32,30,7),(30,20,4),(30,26,5),(34,30,7),(34,34,8)]
colors=[0x37FF,0xF9B0,0x07E0,0xFD20,0xA81F,0xFFE0,0xFFFF,0x041F]
radii=[9,11,13,10,11,14,18]
def rgb565(v):return (v[0]>>3)<<11|(v[1]>>2)<<5|(v[2]>>3)
def rgb(c):return ((c>>11&31)*255//31,(c>>5&63)*255//63,(c&31)*255//31)
def shade(c,k):return (((c>>11&31)*k//256&31)<<11)|(((c>>5&63)*k//256&63)<<5)|((c&31)*k//256)
def make(i):
 w,h,t=spec[i];im=Image.new('RGBA',(48,48));d=ImageDraw.Draw(im);x=24-w//2;y=24-h//2;right=x+w-1;bottom=y+h-1
 for yy in (y,bottom-t+1):
  d.rounded_rectangle((x,yy,right,yy+t-1),2,fill='#111d2b',outline='#718598');d.line((x+2,yy+1,right-2,yy+1),fill='#a9b5c3')
  for xx in range(x+2,right-1,4):d.rectangle((xx,yy+2,xx+1,yy+t-2),fill='#364957')
 pts=[(x+2,y+t-1),(right-6,y+t-1),(right,y+t+3),(right,bottom-t-3),(right-6,bottom-t+1),(x+2,bottom-t+1)]
 d.polygon(pts,fill='#26384b',outline='#8598ac');d.line((x+4,y+t+1,right-6,y+t+1),fill='#99a9b9');d.line((x+4,bottom-t-1,right-6,bottom-t-1),fill='#121b29')
 for yy in (y+t+2,bottom-t-2):
  d.line((x+4,yy,right-7,yy),fill='#36d8ff',width=2)
 for xx in range(x+3,right-4,5):d.point((xx,y+t),fill='#ced7df');d.point((xx,bottom-t),fill='#9faebd')
 if i in (0,3):d.polygon([(x+3,24-3),(right-4,24-5),(right-1,24),(right-4,29),(x+3,27)],fill='#61778b',outline='#a0afbe')
 elif i in (2,5,6):
  for xx in (x+3,right-8):d.rectangle((xx,y+t+2,xx+5,bottom-t-2),fill='#4c6275',outline='#8395a6');d.line((xx+1,24,xx+4,24),fill='#38dfff')
 else:d.rounded_rectangle((x+3,19,right-5,29),2,fill='#52697d',outline='#899dae')
 d.ellipse((17,17,30,30),fill='#13283c',outline='#6c8399');d.ellipse((19,19,28,28),fill='#35c8f4',outline='#b3eaf8');d.ellipse((21,21,26,26),fill='#26384d')
 for yy in (20,27):d.rectangle((x+1,yy,x+3,yy+1),fill='#36d8ff')
 if i==4:d.line((x+5,24,x+11,24),fill='#e8f4ec',width=2);d.line((x+8,21,x+8,27),fill='#e8f4ec',width=2)
 if i==6:
  for yy in (y+4,bottom-4):d.rectangle((x+3,yy-2,right-3,yy+2),outline='#aeb5bd',fill='#254461');d.line((x+5,yy,right-5,yy),fill='#38dfff',width=2)
 return im
atlas=Image.new('RGBA',(52*16,52*56));rows=[]
for i in range(7):
 arr=[]
 for a in range(16):
  im=make(i).rotate(-a*22.5,resample=Image.Resampling.NEAREST);pix=[rgb565(v) if v[3] else 0xF81F for v in im.getdata()];arr.append(pix)
  size=radii[i]*2+14
  for color,c in enumerate(colors):
   tinted=[]
   for px in pix:
    if px==0xF81F:tinted.append((0,0,0,0));continue
    r,g,b=px>>11&31,px>>5&63,px&31
    if b>r+4 and g>r*2+6:px=shade(c,max(45,min(255,(g+b*2)*2)))
    tinted.append((*rgb(px),255))
   out=Image.new('RGBA',(48,48));out.putdata(tinted);out=out.resize((size,size),Image.Resampling.NEAREST);atlas.paste(out,(a*52+(52-size)//2,(i*8+color)*52+(52-size)//2))
 rows.append(arr)
with (ROOT/'HullAssets.h').open('w') as f:
 f.write('#pragma once\nstatic const uint16_t hullPixels[7][16][2304] PROGMEM={\n')
 for row in rows:
  f.write('{\n');
  for pix in row:f.write('{'+','.join(f'0x{x:04X}' for x in pix)+'},\n')
  f.write('},\n')
 f.write('};\n')
atlas.save(ROOT/'desktop/assets/hulls.png')
