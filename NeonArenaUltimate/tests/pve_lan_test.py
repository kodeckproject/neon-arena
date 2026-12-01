"""Three remote players + server ally + four enemy slots; real Linux UDP."""
import os,sys,time,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'desktop'))
from protocol import Client
addr='127.255.255.255';host=subprocess.Popen([str(root/'desktop/native/neon-host'),'0','5','4'],env=dict(os.environ,NEON_BROADCAST=addr),stdout=subprocess.PIPE,text=True)
clients=[Client(addr) for _ in range(3)]
def until(pred,axes=(0,0,0),timeout=10):
    start=time.monotonic()
    while time.monotonic()-start<timeout:
        for c in clients:c.tick(axes)
        if pred():return
        time.sleep(.015)
    raise AssertionError('timeout')
try:
    until(lambda:all(c.parties for c in clients))
    for c in clients:c.join(*next(iter(c.parties)))
    until(lambda:all(c.slot and c.snapshot and c.snapshot[1][6]==15 for c in clients))
    for c in clients:c.ready=True
    until(lambda:all(c.snapshot[1][7]&2 for c in clients))
    for c in clients:
        _,h,t,b,tail=c.snapshot
        assert h[6]==207 and tail[2]==5 and tail[14]==1
        assert t[7][3]==250 and all(t[i][8]==0 for i in range(4))
        assert all(t[i][8]==1 for i in (6,7))
        assert list(tail[8:14])==[120]*6
    until(lambda:all(c.snapshot[1][6]&128 for c in clients) and any(b[2]&1 and (b[2]>>1)&7==7 for b in clients[0].snapshot[3]),(100,0,1))
    print('PvE UDP: 3 clients + ally, AI slot reservation, boss HP, wave/wall state, boss projectiles PASS')
finally:
    for c in clients:c.close()
    host.terminate();print(host.communicate(timeout=3)[0])
