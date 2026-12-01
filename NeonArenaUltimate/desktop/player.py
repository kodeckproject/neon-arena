"""Playable NEON09 LAN client. Python 3 + Tkinter, no pip installs."""
import argparse, math, tkinter as tk
from tkinter import ttk
from pathlib import Path
from protocol import Client,geometry
CLASSES=['Scout','Assault','Heavy','Hunter','Medic','Titan']
HP=[75,110,170,90,120,200];RADII=[9,11,13,10,11,14]
GUNS=['Cannon','Autocannon','Shotgun','Railgun','Rocket','Tesla','Flame','Laser','Mine','Plasma']
COLORS=['#30dfff','#ff407c','#22df65','#ffab35','#ae65ff','#f8ef39','#eeeeee','#3580ff']
NAMES=['Cyan','Pink','Green','Orange','Violet','Yellow','White','Blue']
MAPS=['Neon Foundry','Reactor Core','Frozen Depot','Crimson Vault','Custom Arena'];MODES=['FFA','Team','Domination','CTF','Survival','Boss Rush']
ZONE=[135,125,125,65,125]
WALLS=[[(65,48,18,55),(237,147,18,55),(125,91,70,20),(145,160,30,30),(237,48,40,18),(42,174,40,18)],[(85,45,24,55),(211,150,24,55),(142,75,36,36),(142,139,36,36),(50,145,45,22),(225,70,45,22)],[(75,75,44,22),(201,153,44,22),(145,45,30,47),(145,158,30,47),(55,142,24,35),(241,73,24,35)],[(80,45,36,36),(204,169,36,36),(80,169,36,36),(204,45,36,36),(143,107,34,36),(247,108,28,30)]]
class App:
    def __init__(self,root,client):
        self.root=root;self.client=client;self.mouse=None;self.keys=set();self.items=[];self.last_parties=[]
        root.title('NEON ARENA ULTIMATE / PC');root.configure(bg='#101925')
        top=ttk.Frame(root,padding=8);top.pack(fill='x');self.vars=[]
        for i,(name,values) in enumerate(zip(['Chassis','Weapon','Color','Team','Skill','Armor','Engine'],[CLASSES,GUNS,NAMES,['Cyan','Magenta'],['Turbo','Shield','Repair','EMP','Cloak','Overdrive'],['Standard','Light','Reinforced','Composite'],['Balanced','Sport','Eco']])):
            ttk.Label(top,text=name).grid(row=0,column=i);v=tk.StringVar(value=values[1 if i==0 else 0]);cb=ttk.Combobox(top,textvariable=v,values=values,state='readonly',width=12);cb.grid(row=1,column=i,padx=2);self.vars.append((cb,values,v))
        bar=ttk.Frame(root,padding=5);bar.pack(fill='x');self.parties=ttk.Combobox(bar,state='readonly',width=40);self.parties.pack(side='left');ttk.Button(bar,text='Join party',command=self.join).pack(side='left');self.pin=tk.StringVar(value='0000');ttk.Entry(bar,textvariable=self.pin,width=5,show='*').pack(side='left');self.ready=ttk.Button(bar,text='Ready',command=self.toggle_ready);self.ready.pack(side='left');ttk.Button(bar,text='Leave',command=client.leave).pack(side='left')
        self.cv=tk.Canvas(root,width=640,height=480,bg='#091321',highlightthickness=0);self.cv.pack();self.cv.bind('<Motion>',lambda e:setattr(self,'mouse',(e.x/2,e.y/2)));self.cv.bind('<Leave>',lambda e:setattr(self,'mouse',None));self.status=ttk.Label(root,text='Searching LAN...',padding=6);self.status.pack(fill='x')
        self.tank_atlas=tk.PhotoImage(file=str(Path(__file__).parent/'assets'/'hulls.png'));self.tank_images={}
        self.rubble={}
        self.images=[tk.PhotoImage(file=str(Path(__file__).parent/'assets'/f'map{i}.png')).zoom(2,2) for i in range(4)]
        root.bind_all('<KeyPress>',lambda e:self.keys.add(e.keysym.lower()));root.bind_all('<KeyRelease>',lambda e:self.keys.discard(e.keysym.lower()));root.bind('<FocusOut>',lambda e:self.keys.clear());root.protocol('WM_DELETE_WINDOW',self.close);self.tick()
    def join(self):
        i=self.parties.current()
        if 0<=i<len(self.items):self.client.join(*self.items[i],pin=int(self.pin.get()) if self.pin.get().isdigit() and len(self.pin.get())<=4 else 0);self.cv.focus_set()
    def toggle_ready(self):
        if self.client.slot and self.client.snapshot and not self.client.snapshot[1][7]&2:self.client.ready=not self.client.ready
        self.cv.focus_set()
    def close(self):self.client.close();self.root.destroy()
    def tick(self):
        c=self.client
        c.load=tuple(vals.index(v.get()) for _,vals,v in self.vars)
        x=100*(('d'in self.keys or 'right'in self.keys)-('a'in self.keys or 'left'in self.keys));y=100*(('s'in self.keys or 'down'in self.keys)-('w'in self.keys or 'up'in self.keys));buttons=int('space'in self.keys)|2*int('shift_l'in self.keys or 'shift_r'in self.keys)
        aim=0
        if self.mouse and c.snapshot and c.slot:
            tx,ty=c.snapshot[2][c.slot][:2];aim=round((math.atan2(self.mouse[1]-ty,self.mouse[0]-tx)+math.pi)*255/(2*math.pi));buttons|=4
        try:c.tick((x,y,buttons,aim))
        except OSError as e:self.status.config(text=f'Network error: {e}');self.root.after(500,self.tick);return
        keys=list(c.parties);items=[f'{k[0]&65535:04X} | {MAPS[c.parties[k][1][5]]} | {MODES[c.parties[k][2][2]]} | {bin(c.parties[k][1][6]&255).count("1")}/{4 if c.parties[k][2][2]>=4 else 8}' for k in keys]
        if keys!=self.items or items!=self.last_parties:
            selected=self.items[self.parties.current()] if 0<=self.parties.current()<len(self.items) else None
            self.items=keys;self.last_parties=items;self.parties['values']=items
            if keys:self.parties.current(keys.index(selected) if selected in keys else 0)
            else:self.parties.set('')
        self.ready.config(text='Unready' if c.ready else 'Ready');self.draw();self.root.after(30,self.tick)
    def draw(self):
        c=self.client;cv=self.cv;cv.delete('all')
        if not c.snapshot:
            cv.create_image(0,0,anchor='nw',image=self.images[0]);cv.create_rectangle(75,150,565,330,fill='#101925',outline='#30dfff');cv.create_text(320,210,text='NEON ARENA ULTIMATE',fill='#30dfff',font=('TkDefaultFont',25,'bold'));cv.create_text(320,270,text='Joining...' if c.host else 'Select a LAN party above',fill='white',font=('TkDefaultFont',13));self.status.config(text='WASD / arrows • Space fire • Shift skill');return
        _,h,tanks,shots,tail=c.snapshot;roundid,ready,game,owner,progress,pickups,f0,f1,*extra=tail
        walls=extra[:6];wave,intermission=extra[6:8]
        isboss=lambda i:game>=4 and i==7 and wave>0 and (game==5 or wave in (3,5))
        if h[5]<4:cv.create_image(0,0,anchor='nw',image=self.images[h[5]])
        else:
            for yy in range(64,436,32):
                for xx in range(0,640,32):cv.create_rectangle(xx,yy,xx+31,yy+31,fill='#1a2a3a' if (xx+yy)//32%2 else '#172532',outline='#14202b')
        if not h[7]&2:
            cv.create_rectangle(55,75,585,395,fill='#101925',outline='#30dfff');cv.create_text(320,103,text=f'{MAPS[h[5]]} / {MODES[game]}',fill='#30dfff',font=('TkDefaultFont',18,'bold'))
            for i,t in enumerate(tanks):
                st=('AI reserved' if game>=4 and i>=4 else 'Open slot') if not h[6]&(1<<i) else f'{CLASSES[t[5]%6]} / {GUNS[t[6]%10]} / '+('HOST' if i==0 else 'READY' if ready&(1<<i) else 'NOT READY');cv.create_text(85,135+28*i,text=f'P{i+1} {st}'+('  [YOU]' if i==c.slot else ''),anchor='w',fill=COLORS[t[7]%8] if h[6]&(1<<i) else '#71869a',font=('TkDefaultFont',12))
            cv.create_text(320,370,text='Press Ready, then wait for host to start',fill='white');self.status.config(text='Connected to lobby');return
        for i,(x,y,w,hh) in enumerate(WALLS[h[5]] if h[5]<4 else geometry(tail)):
            hp=walls[i]
            if h[5]==4:
                if hp:cv.create_rectangle(x*2+5,y*2+6,(x+w)*2+5,(y+hh)*2+6,fill='#0a111c',outline='');cv.create_rectangle(x*2,y*2,(x+w)*2,(y+hh)*2,fill='#41556a',outline='#7f9ab0',width=2);cv.create_line(x*2+4,y*2+4,x*2+4,(y+hh)*2-4,fill='#30dfff',width=2)
                else:
                    for k in range(10):
                        px=(x+2+k*13%(w-3))*2;py=(y+2+k*11%(hh-3))*2;cv.create_rectangle(px,py,px+4,py+4,fill='#526377',outline='')
                    continue
            if hp>=120:continue
            if hp==0:
                key=(h[5],i)
                if key not in self.rubble:
                    patch=tk.PhotoImage(width=(w+5)*2,height=(hh+5)*2)
                    for yy in range(0,(hh+5)*2,32):
                        for xx in range(0,(w+5)*2,32):
                            sw=min(32,(w+5)*2-xx);sh=min(32,(hh+5)*2-yy)
                            patch.tk.call(str(patch),'copy',str(self.images[h[5]]),'-from',192,240,192+sw,240+sh,'-to',xx,yy)
                    self.rubble[key]=patch
                cv.create_image(x*2,y*2,anchor='nw',image=self.rubble[key])
                for k in range(12):
                    px=(x+2+(k*17+i*7)%(w-3))*2;py=(y+2+(k*13+i*3)%(hh-3))*2;cv.create_rectangle(px,py,px+4,py+4,fill='#424651',outline='#68788b')
            else:
                cv.create_rectangle((x+2)*2,(y+hh-4)*2,(x+w-2)*2,(y+hh-2)*2,fill='#243444',outline='');cv.create_rectangle((x+2)*2,(y+hh-4)*2,(x+2+(w-4)*hp/120)*2,(y+hh-2)*2,fill='#ffab35',outline='')
                cv.create_line((x+w/2)*2,(y+2)*2,(x+w/2-4)*2,(y+hh/2)*2,fill='#0a1018',width=2)
        if game==3:
            for k,carrier in enumerate((f0,f1)):
                x,y=(28 if k==0 else 292)*2,250;col=COLORS[k]
                cv.create_oval(x-24,y-24,x+24,y+24,outline=col,width=3)
                if carrier<8 and h[6]&(1<<carrier):x,y=tanks[carrier][0]*2,tanks[carrier][1]*2-26
                cv.create_line(x,y-16,x,y+10,fill='white',width=2);cv.create_rectangle(x+2,y-16,x+18,y-4,fill=col,outline='white')
        if game==2:
            y=ZONE[h[5]]*2;cc=['#aaaaaa','#30dfff','#ff407c'][min(owner,2)];cv.create_oval(270,y-50,370,y+50,outline=cc,width=3);cv.create_rectangle(290,y+52,350,y+58,fill='#344557',outline='');cv.create_rectangle(290,y+52,290+min(progress,60),y+58,fill=cc,outline='')
        for i,(x,y) in enumerate([(25,125),(295,125),(130,198)]):
            if pickups&(1<<i):x*=2;y*=2;cv.create_rectangle(x-12,y-12,x+12,y+12,fill='#14654c',outline='#22df65');cv.create_line(x-8,y,x+8,y,fill='white',width=4);cv.create_line(x,y-8,x,y+8,fill='white',width=4)
        for x,y,f in shots:
            if f&1:
                col=COLORS[tanks[(f>>1)&7][7]%8];x*=4;y*=4;cv.create_oval(x-6,y-6,x+6,y+6,fill=col,outline='white')
        for i,t in enumerate(tanks):
            if not h[6]&(1<<i) or not t[3]:continue
            x,y,a,hp,score,cls,gun,color,team,ability,armor,engine,status,body=t
            if status&2 and i!=c.slot and (not h[7]&1 or team!=tanks[c.slot][8]):continue
            cls%=6;gun%=10;col=COLORS[color%8];x*=2;y*=2;ang=a*2*math.pi/255-math.pi;co=math.cos(ang);si=math.sin(ang);r=RADII[cls]*2
            direction=round((body*2*math.pi/255-math.pi)*16/(2*math.pi))%16;spritecls=6 if isboss(i) else cls;key=(spritecls,color%8,direction)
            if key not in self.tank_images:
                left=52*direction;top=52*(spritecls*8+color%8);part=tk.PhotoImage(width=52,height=52);part.tk.call(str(part),'copy',str(self.tank_atlas),'-from',left,top,left+52,top+52);self.tank_images[key]=part.zoom(2,2)
            cv.create_oval(x-r,y-r+4,x+r,y+r+4,fill='#10151c',outline='');cv.create_image(x,y,image=self.tank_images[key]);length=r+10+(12 if gun==3 else 0)
            cv.create_line(x,y,x+co*length,y+si*length,fill=col,width=6);cv.create_line(x,y,x+co*length,y+si*length,fill='#dce8f4',width=2)
            if isboss(i):cv.create_oval(x-44,y-44,x+44,y+44,outline='#ffab35',width=3)
            if status&1:cv.create_oval(x-r-5,y-r-5,x+r+5,y+r+5,outline=col,width=2)
            cv.create_text(x,y-r-10,text=('BOSS' if isboss(i) else f'P{i+1}')+('*' if i==c.slot else ''),fill=('#ff407c' if team else '#30dfff') if h[7]&1 else col)
        cv.create_rectangle(0,0,640,64,fill='#101925',outline='');cv.create_rectangle(0,436,640,480,fill='#101925',outline='')
        for i,t in enumerate(tanks):
            if h[6]&(1<<i):
                col=COLORS[t[7]%8];x=(i%4)*160+10;y=(i//4)*32;cv.create_text(x,y+9,text=f'P{i+1} | {t[4]} K',anchor='w',fill=col);cv.create_rectangle(x,y+18,x+136,y+25,fill='#344557',outline='');cv.create_rectangle(x,y+18,x+136*min(t[3]/(250 if isboss(i) else HP[t[5]%6]),1),y+25,fill=col,outline='')
        cv.create_text(10,457,text=(f'{MODES[game]}  Wave {wave}/{3 if game==5 else 5}' if game>=4 else f'{MODES[game]}   {h[10]}:{h[11]}   Round {roundid}'),anchor='w',fill='#30dfff');cv.create_text(630,457,text='SPACE FIRE / SHIFT SKILL',anchor='e',fill='white')
        if game>=4 and not h[8]:
            if intermission:
                cv.create_rectangle(130,182,510,268,fill='#101925',outline='#22df65');cv.create_text(320,209,text='WAVE CLEARED',fill='#22df65',font=('TkDefaultFont',22,'bold'));cv.create_text(320,248,text=f'Next in {(intermission+29)//30}',fill='white')
            elif not tanks[c.slot][3]:cv.create_text(320,81,text='DOWN - WAIT FOR NEXT WAVE',fill='#ffab35',font=('TkDefaultFont',13,'bold'))
            elif isboss(7) and tanks[7][3]:
                cv.create_rectangle(180,72,460,82,fill='#344557',outline='');cv.create_rectangle(180,72,180+280*tanks[7][3]/250,82,fill='#ffab35',outline='')
        if h[8]:
            won=h[8]==(tanks[c.slot][8]+1 if h[7]&1 else c.slot+1);cv.create_rectangle(100,155,540,315,fill='#101925',outline='#30dfff');cv.create_text(320,215,text='VICTORY' if won else 'DEFEAT',fill='#30dfff' if won else '#ff407c',font=('TkDefaultFont',30,'bold'));cv.create_text(320,270,text='Waiting for host',fill='white')
        self.status.config(text=f'Connected | Player {c.slot+1} | WASD / arrows, Space, Shift')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--broadcast',default='255.255.255.255');a=p.parse_args();root=tk.Tk();App(root,Client(a.broadcast));root.mainloop()
