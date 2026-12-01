"""Exercise the actual Python receive path with loss, duplicates, reorder and stale pages."""
import sys,struct,time
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'desktop'))
from protocol import Client,encode,STATE
class FakeSocket:
    def __init__(self):self.queue=[]
    def recvfrom(self,n):
        if not self.queue:raise BlockingIOError
        return self.queue.pop(0),('127.0.0.1',42725)
    def sendto(self,*args):pass
c=Client(port=0);c.sock.close();c.sock=FakeSocket();c.host=123;c.session=456;c.slot=7;c.last_rx=time.monotonic()
def page(seq,part,mask=255):
    raw=bytearray(encode(123,456,0,seq,STATE,(1,0,0,0,0,0,0)))
    raw[4+16+2]=mask;raw[4+16+5]=part
    return bytes(raw)
def feed(*packets):c.sock.queue.extend(packets);c.tick()
feed(page(1,0));assert c.snapshot is None
feed(page(2,1),page(1,1));assert c.snapshot is None
feed(page(2,0));assert c.snapshot[1][3]==2 and len(c.snapshot[2])==8
feed(page(3,0),page(3,0));assert c.snapshot[1][3]==2
feed(page(3,1,127));assert c.snapshot[1][3]==2
feed(page(4,1),page(4,0));assert c.snapshot[1][3]==4
feed(page(3,0),page(3,1));assert c.snapshot[1][3]==4
print('Lost, duplicate, reordered, inconsistent and stale pages: PASS')
