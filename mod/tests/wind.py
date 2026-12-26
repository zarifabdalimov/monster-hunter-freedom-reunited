# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The plants in the wind (mod/src/wind.c). First: PROFILE=ppsspp-box mod/ppsspp-test.sh build/mhfu-mod.iso "$PWD/build/ppsspp-test/states/<state>.ppst"
    uv run mod/tests/wind.py <port> village [folder]              state axe_village: Pokke, the house and back, a quest and back. A minute
    uv run mod/tests/wind.py <port> areas <folder> <area> ..      state axe_quest: goes through these areas, 10 seconds each, any map: what moves, what it costs,
                                                                  two pictures of the place with the most plants. It takes the texts in mod/wind as they are, without a new build
The hunter goes through an exit that is pointed at the wanted area; an area nobody goes to on foot has no arrival and is left out."""
import sys,asyncio; from village import *; import numpy as np
sys.path.insert(0,str(ROOT/'mod/tools')); import wind
class Wind:
    async def read(s,g):
        s.g=g; m,s.size,_,lists,rest,s.movers,s.corners,s.left=struct.unpack('<8I',await g.rd(ours('now'),32)); s.rest=rest; s.on=lists!=0 and s.movers>0
        s.scale=np.frombuffer(await g.rd(m+16,12),'<f4'); s.first=(ours('end')+0x4000+15)&~15
        if s.on:
            r=np.frombuffer(await g.rd(rest,32*s.movers),np.uint8).reshape(-1,32); s.to=(r[:,:4].copy().view('<u4')[:,0]-s.first)//20; f=r[:,4:].copy().view('<f4'); s.home=f[:,:3]*s.scale; s.side,s.up=f[:,3],f[:,4]
        return s
    async def places(s): return np.frombuffer(await s.g.rd(s.first,20*s.corners),np.uint8).reshape(-1,20)[:,8:].copy().view('<f4')*s.scale
    async def sways(s,seconds=5):
        """how far each corner that may move gets from its place, and the largest step in a fifth of a second"""
        P=[]
        for _ in range(int(seconds*5)): P.append((await s.places())[s.to]); await asyncio.sleep(.2)
        P=np.array(P); return np.linalg.norm(P-s.home,axis=2).max(0),float(np.abs(np.diff(P,axis=0)).max()),P
    async def cost(s,n=20):
        c=[]
        for _ in range(n): c.append(await s.g.u32(ours('wind_cost'))); await asyncio.sleep(.05)
        return max(c)/1000
def arrivals():
    """{area: [(from, x, y, z)]}: the exits of all areas, in their modules"""
    out={}
    for f in (ROOT/'extracted/overlays').glob('stage*.ovl'):
        d=f.read_bytes()
        for o in range(0,len(d)-0x34,4):
            to,q,x,y,z,r,h=struct.unpack_from('<Hh5f',d,o); t=struct.unpack_from('<3f',d,o+0x24)
            if 0<to<270 and q==0 and all(abs(v)<6e4 for v in (x,y,z,*t)) and 50<=r<=6000 and 50<h<9000 and abs(x)+abs(z)>50 and abs(t[0])+abs(t[2])>50: out.setdefault(to,[]).append((int(f.stem[5:]),*t))
    return out
bad=0
def check(ok,text):
    global bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
async def look(w,where):
    far,step,P=await w.sways(); check((far>0).mean()>.99 and np.percentile(far,99)<25,f'{where}: {w.movers} of {w.corners} corners move, at most {far.max():.1f} units, half of them more than {np.median(far):.1f}, {w.left} groups had no room')
    check(step<9,f'{where}: gently, never more than {step:.1f} units in a fifth of a second'); return far,P
async def village(g,out):
    v=await Village().start(g); w=await Wind().read(g); check(w.on,'the wind blows in the village'); far,P=await look(w,'village')
    b=await w.places(); still=np.ones(w.corners,bool); still[w.to]=False; await asyncio.sleep(1); c=await w.places(); check(still.sum()>400 and (b[still]==c[still]).all(),f'{still.sum()} corners stay: roots, trunks')
    X=P[:,:,0]-P[:,:,0].mean(0); k=X.std(0)>.3; q=np.percentile(np.corrcoef(X[:,k].T[::4]),[5,50,95]); check(q[0]<.3,f'not all in step: {q.round(2).tolist()}'); print('      costs',await w.cost(),'ms')
    if out: await g.shot(out+'/wind_village.png')
    await v.speed(300); await v.through(*HOUSE); await v.through(*DOOR); await v.speed(100); await look(await w.read(g),'out of the house')
    await v.speed(300); await v.take(); await v.leave(); await v.speed(100); check(await v.runs(),'a quest'); await v.speed(300)
    await v.abandon(); await v.speed(100); await look(await w.read(g),'back from the quest')
async def areas(g,out,wanted):
    pathlib.Path(out).mkdir(parents=True,exist_ok=True); v=await Village().start(g); ways=arrivals(); P,K=wind.table(wind.read()); at=0x9EFC000; assert len(P)+len(K)<0x4000,'too many for the test'
    await g.wr(at,P+K); await g.wr(ours('wind_table'),struct.pack('<I',at)); await g.wr(ours('wind_kinds'),struct.pack('<I',at+len(P))); await g.wr(ours('wind_pictures'),struct.pack('<I',len(P)//8)); rows=[]
    for to in wanted:
        if to not in ways: print(f'      {to}: no way leads there'); continue
        x=await g.me(); here=await v.area()
        if here==to: print(f'      {to}: already here'); continue
        fn=await g.u32(await g.u32(await g.u32(await g.u32(0x9A4F060)))+0x28); hi,_,lo=struct.unpack('<3I',await g.rd(fn,12)); ex=await g.u32(((hi&0xFFFF)<<16)+struct.unpack('<h',struct.pack('<H',lo&0xFFFF))[0]+0x30)
        _,ax,ay,az,_,h=struct.unpack('<I5f',await g.rd(ex,24)); await g.wr(ex,struct.pack('<I',to)); await g.wr(ex+0x24,struct.pack('<3f',*ways[to][0][1:]))
        async def there():
            if await v.area()==to: return await v.runs()
            await g.wr(x+0x2E4,struct.pack('<h',100)); await v.put(ax,ay+min(h,300),az)
        if not await v.until(there,25,.4): check(False,f'{to}: the hunter does not get there, area {await v.area()}'); return
        await asyncio.sleep(1.2); w=await Wind().read(g)
        if not w.on: print(f'      {to}: nothing moves'); await g.shot(f'{out}/{to}.png'); continue
        far,_=await look(w,str(to)); cost=await w.cost(); print(f'      {to}: {cost:.2f} ms a tick, {await g.u32(ours("wind_ready"))/1000:.1f} ms once'); rows.append((cost,to))
        # the place with the most plants that move, seen from 700 before it
        c=w.home; near=np.array([(np.linalg.norm(c-c[k],axis=1)<500).sum() for k in range(0,len(c),max(len(c)//300,1))]); q=c[near.argmax()*max(len(c)//300,1)]; ground=c[np.linalg.norm(c-q,axis=1)<500][:,1].min(); start=np.array(await g.pos()); d=start-q; d[1]=0; d/=np.linalg.norm(d)+1
        a=int(math.atan2(-d[0],-d[2])/math.tau*65536)&0xFFFF; await v.put(q[0]+700*d[0],ground+60,q[2]+700*d[2],a); await asyncio.sleep(.7); await g.press('ltrigger'); await asyncio.sleep(1)
        for k in (0,1): await g.shot(f'{out}/{to}{"ab"[k]}.png'); await asyncio.sleep(1.3)
        await v.put(*start); await asyncio.sleep(.3)
    if rows: print('      the most:',*[f'{a} {c:.2f} ms' for c,a in sorted(rows,reverse=True)[:5]])
async def f(g):
    if sys.argv[2]=='village': await village(g,sys.argv[3] if len(sys.argv)>3 else None)
    else: await areas(g,sys.argv[3],[*map(int,sys.argv[4:])])
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
