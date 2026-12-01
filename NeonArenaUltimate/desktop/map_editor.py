"""Custom Arena editor. Six destructible rectangles; save/load text maps shared by host and editor."""
import tkinter as tk
from tkinter import ttk,filedialog,messagebox
from protocol import valid_map
DEFAULT=[(72,46,24,36),(228,166,24,36),(112,76,36,16),(172,158,36,16),(218,56,24,20),(78,166,24,20)]
class Editor:
 def __init__(self,root):
  self.root=root;self.rects=list(DEFAULT);self.selected=0;self.drag=None;root.title('NEON ARENA / MAP LAB');self.cv=tk.Canvas(root,width=640,height=480,bg='#152435');self.cv.pack();self.cv.bind('<Button-1>',self.press);self.cv.bind('<B1-Motion>',self.move);self.cv.bind('<ButtonRelease-1>',lambda e:setattr(self,'drag',None));bar=ttk.Frame(root);bar.pack(fill='x');self.vars=[tk.IntVar() for _ in range(4)]
  for i,name in enumerate('XYWH'):
   ttk.Label(bar,text=name).pack(side='left');ttk.Spinbox(bar,from_=8,to=300,increment=2,textvariable=self.vars[i],width=5).pack(side='left')
  ttk.Button(bar,text='Apply',command=self.apply).pack(side='left');ttk.Button(bar,text='Save',command=self.save).pack(side='left');ttk.Button(bar,text='Load',command=self.load).pack(side='left');self.status=ttk.Label(root,text='Drag walls; reserved zones and spawn corridors stay clear.');self.status.pack();self.draw()
 def draw(self):
  c=self.cv;c.delete('all')
  for x in range(0,641,32):c.create_line(x,64,x,436,fill='#25374a')
  for y in range(64,437,32):c.create_line(0,y,640,y,fill='#25374a')
  c.create_rectangle(0,64,96,436,fill='#1d3944',outline='');c.create_rectangle(544,64,640,436,fill='#402c40',outline='')
  for x,y in [(160,125),(130,198)]:c.create_oval((x-30)*2,(y-30)*2,(x+30)*2,(y+30)*2,outline='#55798d',dash=(4,4))
  for i,(x,y,w,h) in enumerate(self.rects):
   c.create_rectangle(x*2,y*2,(x+w)*2,(y+h)*2,fill='#425d73',outline='#ffcf4f' if i==self.selected else '#6ac8dd',width=3);c.create_text(2*x+w,2*y+h,text=str(i+1),fill='white')
  for v,n in zip(self.vars,self.rects[self.selected]):v.set(n)
 def change(self,r):
  rs=list(self.rects);rs[self.selected]=tuple(r)
  if valid_map(rs):self.rects=rs;self.status.config(text='Valid map');self.draw();return True
  self.status.config(text='Invalid: overlap, limits or protected zone');return False
 def apply(self):
  try:self.change([v.get() for v in self.vars])
  except tk.TclError:self.status.config(text='Enter integer values')
 def press(self,e):
  for i,(x,y,w,h) in enumerate(self.rects):
   if x<=e.x/2<=x+w and y<=e.y/2<=y+h:self.selected=i;self.drag=(e.x/2-x,e.y/2-y);self.draw();break
 def move(self,e):
  if self.drag:
   x,y,w,h=self.rects[self.selected];self.change((round((e.x/2-self.drag[0])/2)*2,round((e.y/2-self.drag[1])/2)*2,w,h))
 def save(self):
  f=filedialog.asksaveasfilename(defaultextension='.arena',filetypes=[('Arena','*.arena')]);
  if f:
   with open(f,'w') as out:out.write('\n'.join(' '.join(map(str,r)) for r in self.rects)+'\n')
 def load(self):
  f=filedialog.askopenfilename(filetypes=[('Arena','*.arena')]);
  if f:
   try:
    with open(f) as inp:rs=[tuple(map(int,l.split())) for l in inp if l.strip()]
    if not valid_map(rs):raise ValueError('Invalid map')
    self.rects=rs;self.draw()
   except (ValueError,OSError) as e:messagebox.showerror('Map error',str(e))
if __name__=='__main__':root=tk.Tk();Editor(root);root.mainloop()
