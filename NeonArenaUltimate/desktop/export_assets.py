"""Export the actual firmware's RGB565 map and tank pixels into PNG assets.
Requires Pillow only to regenerate artwork; the client itself uses stock Tkinter.
"""
from pathlib import Path
import re
from PIL import Image
ROOT=Path(__file__).resolve().parents[1]
v=[int(x,16) for x in re.findall(r'0x[0-9A-Fa-f]{4}',(ROOT/'Assets.h').read_text())]
OUT=ROOT/'desktop/assets';OUT.mkdir(exist_ok=True)
def rgb(c):return ((c>>11&31)*255//31,(c>>5&63)*255//63,(c&31)*255//31)
def shade(c,k):return (((c>>11&31)*k//256&31)<<11)|(((c>>5&63)*k//256&63)<<5)|((c&31)*k//256)
for i in range(4):
 im=Image.new('RGB',(320,240));im.putdata([rgb(x) for x in v[i*76800:(i+1)*76800]]);im.save(OUT/f'map{i}.png')
sprites=v[4*76800:4*76800+16*1296];assert len(sprites)==16*1296
palette=[0x37FF,0xF9B0,0x07E0,0xFD20,0xA81F,0xFFE0,0xFFFF,0x041F]
radii=[9,11,13,10,11,14]
# 48 rows, 16 directions, 44 px cells, transparent. Same resizing/tint as firmware.
atlas=Image.new('RGBA',(44*16,44*48))
for cls,radius in enumerate(radii):
 size=radius*2+14
 for col,color in enumerate(palette):
  for a in range(16):
   pix=[];sprite=sprites[a*1296:(a+1)*1296]
   for sy in range(size):
    for sx in range(size):
     px=sprite[(sy*36//size)*36+sx*36//size]
     if px==0xF81F:pix.append((0,0,0,0));continue
     r,g,b=px>>11&31,px>>5&63,px&31
     if b>r+4 and g>r*2+6:px=shade(color,max(45,min(255,(g+b*2)*2)))
     pix.append((*rgb(px),255))
   im=Image.new('RGBA',(size,size));im.putdata(pix);atlas.paste(im,(44*a+(44-size)//2,44*(cls*8+col)+(44-size)//2))
atlas.save(OUT/'tanks.png')
