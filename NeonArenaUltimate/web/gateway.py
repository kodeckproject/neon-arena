"""HTTP/WebSocket browser bridge for NEON09. Never forwards arbitrary datagrams.
Install aiohttp. Keep UDP on a trusted LAN/loopback, expose HTTPS only.
"""
import argparse,asyncio,hmac,json,os,secrets,ssl,sys,time,math
from pathlib import Path
from aiohttp import web,WSMsgType
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'desktop'))
from protocol import Client,geometry
LIMITS=(6,10,8,2,6,4,3)

def integer(v,lo,hi):
 if type(v) is not int or not lo<=v<=hi:raise ValueError('invalid integer')
 return v

def leaderboard(path):
 rows={}
 if not path or not Path(path).exists():return []
 # A trusted server-side results file; no score submissions from clients.
 with open(path) as f:
  for line in f:
   try:
    for p in json.loads(line)['players']:
     row=rows.setdefault(p['id'],{'id':f"{p['id']:08X}",'matches':0,'wins':0,'kills':0})
     row['matches']+=1;row['wins']+=p['win'];row['kills']+=p['kills']
   except (ValueError,KeyError,TypeError):continue
 return sorted(rows.values(),key=lambda x:(-x['wins'],-x['kills'],x['id']))[:50]

class Session:
 def __init__(self,broadcast):
  self.client=Client(broadcast);self.token=secrets.token_urlsafe(24);self.connected=False;self.until=0;self.axes=(0,0,0,0);self.last_input=0

async def home(req):return web.FileResponse(ROOT/'web/index.html')
async def ranking(req):
 # Only local installations without a token may read rankings without auth.
 expected=req.app['token'];given=req.headers.get('Authorization','')
 if expected and not hmac.compare_digest(given,'Bearer '+expected):raise web.HTTPUnauthorized()
 return web.json_response(leaderboard(req.app['results']))

async def ws_handler(req):
 origin=req.headers.get('Origin')
 allowed=req.app['origin']
 if origin and allowed and origin!=allowed:raise web.HTTPForbidden()
 if origin and not allowed and origin.split('://')[-1]!=req.host:raise web.HTTPForbidden()
 if req.app['connections']>=20:raise web.HTTPServiceUnavailable()
 req.app['connections']+=1
 ws=web.WebSocketResponse(max_msg_size=4096,heartbeat=10);s=None
 try:
  await ws.prepare(req)
  first=await asyncio.wait_for(ws.receive(),5)
  if first.type!=WSMsgType.TEXT:return ws
  a=json.loads(first.data);expected=req.app['token'];given=a.get('key','')
  if not isinstance(given,str) or not hmac.compare_digest(given,expected):await ws.send_json({'error':'Access denied'});return ws
  sessions=req.app['sessions'];now=time.monotonic()
  for token,old in list(sessions.items()):
   if not old.connected and now>old.until:old.client.close();del sessions[token]
  resume=a.get('resume','');s=sessions.get(resume) if isinstance(resume,str) else None
  if s and s.connected:await ws.send_json({'error':'Session already in use'});s=None;return ws
  if s is None:
   if len(sessions)>=16:await ws.send_json({'error':'Gateway full'});return ws
   s=Session(req.app['broadcast']);sessions[s.token]=s
  s.connected=True;s.axes=(0,0,0,0);s.last_input=0;c=s.client
  await ws.send_json({'resume':s.token,'id':f'{c.identity:08X}'})
  last_push=0;rate_start=time.monotonic();rate=0
  while not ws.closed:
   now=time.monotonic()
   try:m=await asyncio.wait_for(ws.receive(),.02)
   except asyncio.TimeoutError:m=None
   if m is not None:
    if m.type in (WSMsgType.CLOSE,WSMsgType.CLOSED,WSMsgType.ERROR):break
    if m.type==WSMsgType.TEXT:
     rate+=1
     if now-rate_start>=1:rate=0;rate_start=now
     if rate>90:await ws.close(code=1008,message=b'rate limit');break
     try:
      d=json.loads(m.data);cmd=d.get('cmd')
      if cmd=='input':s.axes=(integer(d['x'],-100,100),integer(d['y'],-100,100),integer(d['buttons'],0,7),integer(d.get('aim',0),0,255));s.last_input=now
      elif cmd=='join':
       h=integer(d['host'],1,0xffffffff);session=integer(d['session'],1,0xffffffff)
       if (h,session) not in c.parties:raise ValueError('unknown party')
       c.join(h,session,integer(d.get('pin',0),0,9999))
      elif cmd=='load':
       if not isinstance(d.get('load'),list) or len(d['load'])!=7:raise ValueError('invalid loadout')
       c.load=tuple(integer(v,0,n-1) for v,n in zip(d['load'],LIMITS))
      elif cmd=='ready':
       if c.slot and c.snapshot and not c.snapshot[1][7]&2:c.ready=not c.ready
      elif cmd=='leave':c.leave()
      else:raise ValueError('unknown command')
     except (ValueError,TypeError,KeyError,AttributeError):await ws.send_json({'error':'Invalid request'})
   c.tick(s.axes if now-s.last_input<.25 else (0,0,0,0))
   if now-last_push>=.05:
    last_push=now
    parties=[{'host':h,'session':ss,'map':v[1][5],'mode':v[2][2],'count':v[1][6].bit_count(),'private':bool(v[1][7]&4)} for (h,ss),v in c.parties.items()]
    snap=None
    if c.snapshot:
     _,h,t,b,tail=c.snapshot;snap={'map':h[5],'mask':h[6],'flags':h[7],'winner':h[8],'score':[h[10],h[11]],'tanks':t,'shots':b,'tail':tail[:16],'walls':geometry(tail) if h[5]==4 else None}
    await ws.send_json({'parties':parties,'slot':c.slot,'host':c.host,'ready':c.ready,'snapshot':snap,'reconnecting':bool(c.host and now-c.last_rx>1.5)})
 except (asyncio.TimeoutError,ValueError,TypeError,AttributeError,ConnectionError,OSError):pass
 finally:
  if s:s.connected=False;s.axes=(0,0,0,0);s.until=time.monotonic()+20
  req.app['connections']-=1
  await ws.close()
 return ws

async def sweep(app):
 while True:
  await asyncio.sleep(.2);now=time.monotonic()
  for token,s in list(app['sessions'].items()):
   if not s.connected:
    if now>s.until:s.client.close();del app['sessions'][token]
    else:
     try:s.client.tick((0,0,0,0))
     except OSError:pass
async def background(app):
 task=asyncio.create_task(sweep(app));yield;task.cancel()
 try:await task
 except asyncio.CancelledError:pass
 for s in app['sessions'].values():s.client.close()

def app_for(broadcast='127.255.255.255',token='',origin='',results=None):
 app=web.Application(client_max_size=8192);app['broadcast']=broadcast;app['token']=token;app['origin']=origin;app['results']=results;app['sessions']={};app['connections']=0;app.cleanup_ctx.append(background)
 app.router.add_get('/',home);app.router.add_get('/ws',ws_handler);app.router.add_get('/leaderboard',ranking);app.router.add_static('/assets',ROOT/'desktop/assets');return app
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('--bind',default='127.0.0.1');p.add_argument('--port',type=int,default=8080);p.add_argument('--broadcast',default='127.255.255.255');p.add_argument('--cert');p.add_argument('--key');p.add_argument('--origin',default=os.getenv('NEON_ORIGIN',''));p.add_argument('--results',default=os.getenv('NEON_RESULTS','results.jsonl'));a=p.parse_args();token=os.getenv('NEON_ACCESS_KEY','');ctx=None
 if a.cert and a.key:ctx=ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER);ctx.load_cert_chain(a.cert,a.key)
 if a.bind not in ('127.0.0.1','::1','localhost') and (len(token)<16 or not ctx):p.error('Non-loopback requires TLS cert/key and NEON_ACCESS_KEY (>=16 chars). Or use a TLS reverse proxy to loopback.')
 web.run_app(app_for(a.broadcast,token,a.origin,a.results),host=a.bind,port=a.port,ssl_context=ctx)
