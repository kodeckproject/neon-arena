"""Real UDP: seven human clients plus a native host bot, two-page snapshots."""
import os,sys,time,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1];sys.path.insert(0,str(root/'desktop'))
from protocol import Client
addr='127.255.255.255'
host=subprocess.Popen([str(root/'desktop/native/neon-host'),'0','3','8'],env=dict(os.environ,NEON_BROADCAST=addr),stdout=subprocess.PIPE,text=True)
clients=[Client(addr) for _ in range(7)]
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
    until(lambda:all(c.slot and c.snapshot and c.snapshot[1][6]==255 for c in clients))
    assert {c.slot for c in clients}==set(range(1,8))
    for c in clients:c.ready=True
    until(lambda:all(c.snapshot[1][7]&2 for c in clients))
    assert all(len(c.snapshot[2])==8 and len(c.snapshot[3])==48 for c in clients)
    c=next(c for c in clients if c.slot==7)
    until(lambda:any(b[2]&1 and (b[2]>>1)&7==7 for b in c.snapshot[3]),(0,0,1))
    assert all(c.snapshot[4][2]==3 for c in clients)
    print('7 UDP clients + host bot; unique slots, full snapshots, ready, CTF, slot 7 firing: PASS')
finally:
    for c in clients:c.close()
    host.terminate();print(host.communicate(timeout=3)[0])
