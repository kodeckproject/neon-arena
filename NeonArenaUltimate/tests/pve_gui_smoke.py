"""Optional display test: start C++ host, exercise Tk client, capture an actual frame if requested."""
import os,sys,subprocess,tkinter as tk
from pathlib import Path
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'desktop'))
from player import App
from protocol import Client
addr='127.255.255.255';host=subprocess.Popen([str(root/'desktop/native/neon-host'),'0','5','4'],env=dict(os.environ,NEON_BROADCAST=addr),stdout=subprocess.DEVNULL)
r=tk.Tk();a=App(r,Client(addr));stage=0;success=False;extras=[Client(addr) for _ in range(2)]

def poll():
 global stage,success
 for c in extras:
  c.tick((0,0,1 if stage>=2 else 0))
  if not c.host and c.parties:c.join(*next(iter(c.parties)))
  if c.slot and c.snapshot and not c.snapshot[1][7]&2:c.ready=True
 if stage==0 and a.items:a.join();stage=1
 elif stage==1 and a.client.snapshot:a.toggle_ready();stage=2
 elif stage==2 and a.client.snapshot and a.client.snapshot[1][7]&2:a.keys.update(['w','space']);stage=3;r.after(3100,capture)
 r.after(100,poll)
def capture():
 global success
 a.keys.clear();r.update_idletasks();assert a.client.snapshot[1][7]&2;assert a.cv.find_all();success=True
 if len(sys.argv)>1:
  from PIL import ImageGrab
  x,y=a.cv.winfo_rootx(),a.cv.winfo_rooty();ImageGrab.grab(bbox=(x,y,x+640,y+480)).save(sys.argv[1])
 r.quit()
try:
 r.after(100,poll);r.after(10000,r.quit);r.mainloop();assert success;print('Tk live lobby + match rendering PASS')
finally:
 for c in extras:c.close()
 a.client.close();r.destroy();host.terminate();host.wait(timeout=3)
