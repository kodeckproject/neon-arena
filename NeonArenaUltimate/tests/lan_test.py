import os,sys,time,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'desktop'))
from protocol import Client,SIZE,decode,encode,CONTROL
assert SIZE==198 and decode(encode(1,2,3,4,CONTROL,(1,0,0,0,0,0,0),(100,-100,3),True,2,1))[1][-4:]==(100,-100,3,0)
addr='127.255.255.255';env=dict(os.environ,NEON_BROADCAST=addr)
host=subprocess.Popen([str(root/'desktop/native/neon-host'),'0','2'],env=env,stdout=subprocess.PIPE,text=True)
c=Client(addr)
def until(pred,axes=(0,0,0),timeout=7):
    start=time.monotonic()
    while time.monotonic()-start<timeout:
        c.tick(axes)
        if pred():return
        time.sleep(.015)
    raise AssertionError('timeout')
try:
    until(lambda:bool(c.parties));c.join(*next(iter(c.parties)));until(lambda:c.slot and c.snapshot is not None)
    assert c.game==2 and not c.snapshot[1][7]&2;c.ready=True
    until(lambda:c.snapshot is not None and c.snapshot[1][7]&2)
    x=c.snapshot[2][c.slot][0];until(lambda:c.snapshot[2][c.slot][0]<x-10,(-100,0,1));assert c.snapshot[4][0]==1
    until(lambda:any(b[2]&1 and (b[2]>>1)&7==c.slot for b in c.snapshot[3]),(0,-100,1))
    print('UDP discovery, assignment, ready, match start, movement and firing: PASS')
finally:
    c.close();host.terminate();print(host.communicate(timeout=3)[0])
