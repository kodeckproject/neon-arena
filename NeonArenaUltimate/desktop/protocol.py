"""NEON09 wire protocol, little endian, no dependencies."""
import socket, struct, time, secrets
MAGIC=0x4E413039
PORT=42725
AD,HELLO,ASSIGN,CONTROL,STATE,LEAVE,HANDOFF=range(1,8)
HEADER=struct.Struct('<IIII8B7BbbBB')
TANK=struct.Struct('<H12B')
SHOT=struct.Struct('<3B')
TAIL=struct.Struct('<H15B')
EXT=struct.Struct("<4B12BH")
SIZE=HEADER.size+4*TANK.size+24*SHOT.size+TAIL.size+EXT.size
assert SIZE==198

def decode(data):
    if len(data)!=SIZE+4:return None
    sender,=struct.unpack_from('<I',data)
    h=HEADER.unpack_from(data,4)
    if not sender or h[0]!=MAGIC or not 1<=h[4]<=7 or h[5]>=5:return None
    pos=4+HEADER.size
    tanks=[TANK.unpack_from(data,pos+i*TANK.size) for i in range(4)]
    pos+=4*TANK.size
    shots=[SHOT.unpack_from(data,pos+i*SHOT.size) for i in range(24)]
    tail=TAIL.unpack_from(data,pos+24*SHOT.size)
    if tail[2]>5:return None
    ext=EXT.unpack_from(data,pos+24*SHOT.size+TAIL.size)
    tanks=[t+(ext[i],) for i,t in enumerate(tanks)]
    return sender,h,tanks,shots,tail+ext[4:]

def encode(sender, session, target, seq, kind, load, axes=(0,0,0), ready=False, map_id=0, game=0, pin=0):
    axes=tuple(axes)+(0,) if len(axes)==3 else tuple(axes)
    return struct.pack('<I',sender)+HEADER.pack(MAGIC,session,target,seq,kind,map_id,0,0,0,0,0,0,*load,*axes)+bytes(4*TANK.size+24*SHOT.size)+TAIL.pack(0,int(ready),game,0,0,0,255,255,*([120]*6),0,0)+EXT.pack(*([0]*16),pin)

def geometry(tail):
    return [tuple(n*2 for n in tail[16+i*4:20+i*4]) for i in range(6)]

def valid_map(rects):
    if len(rects)!=6:return False
    for i,r in enumerate(rects):
        if len(r)!=4 or any(type(n)!=int or n%2 for n in r):return False
        x,y,w,h=r
        if not (48<=x and 36<=y and 8<=w<=60 and 8<=h<=60 and x+w<=272 and y+h<=214):return False
        for xx,yy,ww,hh in rects[:i]:
            if x<xx+ww+4 and x+w+4>xx and y<yy+hh+4 and y+h+4>yy:return False
        for xx,yy in ((160,125),(130,198)):
            if (xx-max(x,min(x+w,xx)))**2+(yy-max(y,min(y+h,yy)))**2<900:return False
    return True

class Client:
    def __init__(self, broadcast='255.255.255.255', port=PORT, bind=''):
        self.sock=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
        self.sock.setsockopt(socket.SOL_SOCKET,socket.SO_REUSEADDR,1)
        self.sock.setsockopt(socket.SOL_SOCKET,socket.SO_BROADCAST,1)
        self.sock.bind((bind,port)); self.sock.setblocking(False)
        self.dest=(broadcast,port); self.identity=secrets.randbits(32)|1
        self.pin=0;self.parties={};self.host=0;self.session=0;self.slot=0;self.seq=0;self.lastseq=None;self.pending={};self.pending_seq=None;self.last_rx=0;self.last_tx=0;self.snapshot=None;self.ready=False;self.map=0;self.game=0;self.load=(1,0,0,0,0,0,0)
    def send(self,kind,axes=(0,0,0)):
        self.seq=(self.seq+1)&0xffffffff
        self.sock.sendto(encode(self.identity,self.session,self.host,self.seq,kind,self.load,axes,self.ready,self.map,self.game,self.pin if kind==HELLO else 0),self.dest)
    def join(self, host, session, pin=0):
        if self.host:self.leave()
        self.host=host;self.session=session;self.pin=int(pin);self.last_rx=time.monotonic();self.last_tx=0
    def leave(self):
        if self.host:
            try:self.send(LEAVE)
            except OSError:pass
        self.host=self.session=self.slot=0;self.snapshot=None;self.ready=False;self.lastseq=None;self.pending={};self.pending_seq=None
    def tick(self,axes=(0,0,0)):
        now=time.monotonic()
        for _ in range(100):
            try:data,addr=self.sock.recvfrom(1024)
            except BlockingIOError:break
            d=decode(data)
            if not d:continue
            sender,h,t,b,tail=d
            if sender==self.identity or h[2] not in (0,self.identity):continue
            if h[4]==AD:self.parties[(sender,h[1])]=(now,h,tail)
            if sender!=self.host or h[1]!=self.session:continue
            if h[4]==HANDOFF and 0<h[9]<8:
                replacement,next_session=struct.unpack("<II",bytes(tail[16:24]))
                if replacement and replacement!=self.host and next_session:
                    pin=self.pin;self.join(replacement,next_session,pin);continue
            if h[4]==ASSIGN and 0<h[9]<8:self.slot=h[9];self.last_rx=now
            if h[4]==STATE and self.slot and h[9]<2:
                delta=(h[3]-self.lastseq)&0xffffffff if self.lastseq is not None else 1
                if not 0<delta<0x80000000:continue
                if self.pending_seq is None or 0<(h[3]-self.pending_seq)&0xffffffff<0x80000000:
                    self.pending_seq=h[3];self.pending={}
                if h[3]!=self.pending_seq:continue
                self.pending[h[9]]=d
                if len(self.pending)!=2:continue
                a,z=self.pending[0],self.pending[1];self.pending={};self.pending_seq=None
                if a[1][:9]!=z[1][:9] or a[1][10:]!=z[1][10:] or a[4][:16]!=z[4][:16]:continue
                sender,h,t,b,tail=a[0],a[1],a[2]+z[2],a[3]+z[3],a[4][:16]+a[4][16:28]+z[4][16:28];d=sender,h,t,b,tail
                if h[5]==4 and not valid_map(geometry(tail)):continue
                if not h[6]&(1<<self.slot):self.leave();continue
                self.lastseq=h[3];self.last_rx=now
                if (self.map,self.game)!=(h[5],tail[2]) or h[7]&2:self.ready=False
                self.map,self.game=h[5],tail[2];self.snapshot=d
        self.parties={k:v for k,v in self.parties.items() if now-v[0]<2.5}
        if self.host:
            if now-self.last_rx>20:self.leave();return
            reconnecting=now-self.last_rx>1.5
            if now-self.last_tx>=(.033 if self.slot and not reconnecting else .25):
                self.last_tx=now;self.send(CONTROL if self.slot and not reconnecting else HELLO,axes if self.slot and not reconnecting else (0,0,0))
    def close(self):self.leave();self.sock.close()
