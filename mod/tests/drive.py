"""Helpers for the tests in this folder: memory, buttons, stick and screenshots of a running PPSSPP."""
import asyncio,base64,json,pathlib,struct,sys,math,websockets
import websockets.asyncio.messages; websockets.asyncio.messages.MAX_FRAGMENTS=1<<20
class G:
    def __init__(s,ws,url=None): s.ws=ws; s.n=0; s.url=url
    async def ask(s,e,**k):
        s.n+=1; t=str(s.n); await s.ws.send(json.dumps({"event":e,"ticket":t,**k}))
        while True:
            try: r=json.loads(await asyncio.wait_for(s.ws.recv(),10))
            except TimeoutError: # PPSSPP can miss the end of a memory.read or write (Core_RunOnCPUThread): that connection never answers again, the game runs on
                if e not in ("memory.read","memory.write") or not s.url: raise
                print("      the debugger hangs: a new connection",flush=True); s.ws=await websockets.connect(s.url,subprotocols=["debugger.ppsspp.org"],max_size=None); return await s.ask(e,**k)
            if r.get("ticket")==t: return r
    async def rd(s,a,n): return base64.b64decode((await s.ask("memory.read",address=a,size=n))["base64"])
    async def wr(s,a,b): await s.ask("memory.write",address=a,base64=base64.b64encode(b).decode())
    async def u32(s,a): return struct.unpack("<I",await s.rd(a,4))[0]
    async def me(s): return await s.u32(0x9A4F088)
    async def pos(s): return struct.unpack("<3f",await s.rd(await s.me()+0x200,12))
    async def stick(s,x,y): await s.ask("input.analog.send",x=x,y=y,stick="left")
    async def press(s,b,d=4): await s.ask("input.buttons.press",button=b,duration=d)
    async def shot(s,f):
        await s.ws.send('{"event":"cpu.stepping"}'); await asyncio.sleep(.25)
        r=await s.ask("gpu.buffer.screenshot",type="uri"); await s.ws.send('{"event":"cpu.resume"}'); await asyncio.sleep(.1)
        open(f,"wb").write(base64.b64decode(r["uri"].split(",",1)[1]))
BOOT_BASE=0x8801A4C # address of the first byte of the file BOOT.BIN, for its code
def build(new,loaded=("game_task.ovl","game_sub.ovl")):
    """{address: bytes} of every unit that differs between the original and our build, whole: a save state may hold
    a third version, so the equal parts count too. The bytes are those of the build asked for."""
    root=pathlib.Path(__file__).resolve().parents[2]; out={}
    e=root/"build/mod/hooked/extra.bin"
    if new and e.exists(): out[0x9E00000]=e.read_bytes() # our own code, see mod/tools/extra.py
    for name,base,src in (("BOOT.BIN",BOOT_BASE,"src"),("overlays/game_task.ovl",0x9A5F200,"src/overlays/game_task"),("overlays/lobby_task.ovl",0x9A5F200,"src/overlays/lobby_task"),("overlays/arcade_task.ovl",0x9A5F200,"src/overlays/arcade_task"),("overlays/game_sub.ovl",0x9C19000,"src/overlays/game_sub")):
        if name!="BOOT.BIN" and name.split("/")[1] not in loaded: continue
        a=(root/"extracted"/name).read_bytes(); b=next((p for p in (root/"build/mod/hooked"/name,root/"build/mod"/name) if p.exists()),root/"extracted"/name).read_bytes(); n=min(len(a),len(b))
        units=sorted({int(f.name[5:13],16)-base for f in (root/src).glob("unit_*")})
        for u,v in zip(units,units[1:]):
            if a[u:v]==b[u:v]: continue
            if not 0x8931000<=base+u<0x9A5F200: out[base+u]=(b if new else a)[u:v]
            else: # data, which the running game has changed too: only our words
                for k in range(u,v,4):
                    if a[k:k+4]!=b[k:k+4]: out[base+k]=(b if new else a)[k:k+4]
        last=units[-1] # behind the code: data, jump tables
        for k in range(last,n,64):
            e=min(k+64,n)
            if a[k:e]!=b[k:e]: out[base+k]=(b if new else a)[k:e]
    return out
async def patch(g,new):
    """A save state holds old code: write the current one (or the original) into the running game."""
    for _ in range(40): # never while the game runs the code, nor while one of our functions is on the stack
        await g.ws.send('{"event":"cpu.stepping"}'); await asyncio.sleep(.3); r=(await g.ask("cpu.getAllRegs"))["categories"][0]; r=dict(zip(r["registerNames"],r["uintValues"]))
        stack=await g.rd(r["sp"],min(0x3000,0x9FFFF00-r["sp"])) if 0x9FE0000<r["sp"]<0x9FFFF00 else b""; sp=len(stack)//4*4
        if not any(0x9E00000<=a<0x9F00000 for a in (r["pc"],r["ra"],*struct.unpack(f"<{sp//4}I",stack[:sp]))): break
        await g.ws.send('{"event":"cpu.resume"}'); await asyncio.sleep(.05)
    else: raise SystemExit("patch: our code is always running")
    ok=True; names=[(await g.rd(a+32,32)).split(b"\0")[0].decode("latin1") for a in (0x9A5F200,0x9C19000)] # a module that is not there comes from the disc later
    for a,b in build(new,names).items(): await g.wr(a,b); ok&=await g.rd(a,len(b))==b
    await g.ws.send('{"event":"cpu.resume"}'); await asyncio.sleep(.2); return ok
ROOT=pathlib.Path(__file__).resolve().parents[2]
def ours(name):
    """the address of something in our own code"""
    b=(ROOT/"build/mod/hooked/extra.elf").read_bytes(); at,=struct.unpack_from("<I",b,32); size,n=struct.unpack_from("<2H",b,46); H=[struct.unpack_from("<10I",b,at+size*k) for k in range(n)]
    for h in H:
        if h[1]==2:
            for o in range(h[4],h[4]+h[5],16):
                k=H[h[6]][4]+struct.unpack_from("<I",b,o)[0]
                if b[k:b.index(b"\0",k)]==name.encode(): return struct.unpack_from("<I",b,o+4)[0]
    raise KeyError(name)
async def motion_file(g):
    """where the motions of the hunter's weapon are in a quest: 7 tables {count, offset}; the attacks of the axe need more than 0x28 slots"""
    at=None
    for a in range(0x8A00000,0x9DB0000,0x100000):
        b=await g.rd(a,0x100040)
        for k in range(0,0x100000,16):
            t=struct.unpack_from('<14I',b,k)
            if t[1]==56 and t[3]==56+4*t[0] and t[5]==t[3]+4*t[2] and 0x28<t[8]<0x60 and t[9]==t[7]+4*t[6]: at=a+k
    return at
async def current(g,motions=6657):
    """A state of `mod/play.sh states` holds the build itself: checks that and writes nothing. False: the state is older than the build."""
    old=[]; names=[(await g.rd(a+32,32)).split(b"\0")[0].decode("latin1") for a in (0x9A5F200,0x9C19000)]
    for a,b in build(True,names).items():
        if a==0x9E00000: b=b[:ours_data()-a] # behind it: data, which the game has changed
        if await g.rd(a,len(b))!=b: old.append(f'{a:x}')
    f=(ROOT/f'build/new_files/{motions}.bin').read_bytes(); at=await motion_file(g) # the tables in front are changed by the game: standing and running in the cold
    if not at or (await g.rd(at,len(f)))[0x540:]!=f[0x540:]: old.append(f'motions {motions}')
    if old: print('FAIL the state is older than the build, make it again: mod/play.sh states. Different:',*old[:9])
    return not old
def ours_data():
    """where the data of our code begins"""
    b=(ROOT/"build/mod/hooked/extra.elf").read_bytes(); at,=struct.unpack_from("<I",b,32); size,n=struct.unpack_from("<2H",b,46)
    return min(h[3] for h in (struct.unpack_from("<10I",b,at+size*k) for k in range(n)) if h[2]&3==3 and h[5]) # sections that can be written
async def files(g):
    """The file tables of our ISO, over those in an older save state (also the files beyond the table, mod/src/files.c)."""
    import mhdata as M
    a=M.Data(next(p for p in ROOT.glob("*.iso") if "Unite" in p.name))
    with open(ROOT/"build/mhfu-mod.iso","rb") as f: f.seek(a.base); h=a.decrypt(f.read(0x6840+M.SIZE_BYTES),0)
    q=await g.u32(0x89CC434); await g.wr(q+0x2AC0,h[:0x6840]); await g.wr(q+0x1140,h[0x6840:])
    first,=struct.unpack_from("<I",h,0x683C); more=(ROOT/"build/new_files/axe_files.raw").read_bytes()
    await g.wr(q+0x2AC0+4*39458,b"".join(struct.pack("<I",first+n) for n, in struct.iter_unpack("<I",more)))
LENT=464 # record of the sword that the training quest lends
async def lend(g,axe=1):
    """the training quest lends Switch Axe 1-71 of Portable 3rd instead of its sword; returns the model"""
    t=ours("axe_records"); r=await g.rd(t+24*(1150+axe),24); await g.wr(t+24*LENT,r); return struct.unpack_from("<H",r)[0]-553 # its model
async def lend_record(g,record):
    """the training quest lends this weapon of the game"""
    t=ours("axe_records"); await g.wr(t+24*LENT,await g.rd(t+24*record,24))
async def school(g):
    """from the save state `school` into the training quest, up to the moment the hunter can move; returns the hunter"""
    for b in ('cross','cross','left','cross'): await g.press(b); await asyncio.sleep(1.1)
    await asyncio.sleep(10); await g.press('circle'); await asyncio.sleep(1.5); x=await g.me()
    a=await g.rd(x+0x90,4); await asyncio.sleep(.2); assert a!=await g.rd(x+0x90,4),'the quest does not run'
    return x
async def moves(g,x,*buttons,look=None,home=None):
    """press each (a+b together; up, down, left, right: the stick; a@60: at frame 60 of the motion;
    a~1.5: held so many seconds; -@60: nothing, only wait; a*5: five quick taps, as presses during the stop of a blow are lost); returns the attack motions seen,
    how far and to which angle the hunter went. look(motion, frame) is awaited on every look."""
    if home: await g.wr(x+0x200,struct.pack('<3f',*home)); await asyncio.sleep(.2); await g.press('ltrigger'); await asyncio.sleep(.8) # far from the start the instructor talks; L: camera behind
    seen=[]; p=await g.pos(); now=asyncio.get_running_loop().time; way={'up':(0,1),'down':(0,-1),'left':(-1,0),'right':(1,0)}
    async def watch(s,rest=9):
        t=now()+s; last=now()
        while now()<t and now()-last<rest:
            r=await g.rd(x+0x90,0x296); m=struct.unpack_from('<H',r,0x294)[0]; t0=struct.unpack_from('<f',r)[0]
            if m>1400:
                last=now()
                if m not in seen[-1:]: seen.append(m)
            if look:
                await look(m,t0)
                if m>1400: last=now() # a picture takes long
            await asyncio.sleep(.015)
    for b in buttons:
        b,_,at=b.partition('@'); b,_,hold=b.partition('~'); b,_,taps=b.partition('*'); end=now()+4; keys=[k for k in b.split('+') if k not in way and k!='-']
        while at and now()<end and not int(at)<=struct.unpack('<f',await g.rd(x+0x90,4))[0]<int(at)+16: await watch(.01)
        for k in b.split('+'):
            if k in way: await g.stick(*way[k]); await watch(.05)
        for _ in range(int(taps or 1)-1):
            for on in (True,False): await g.ask('input.buttons.send',buttons={k:on for k in keys}); await watch(.05)
        for on in (True,False): await g.ask('input.buttons.send',buttons={k:on for k in keys}); await watch(float(hold or .07) if on else .25)
        await g.stick(0,0)
    await watch(8,.5); q=await g.pos(); return seen,math.dist(p,q),math.atan2(q[0]-p[0],q[2]-p[2])
async def monsters(g,m):
    """objects like the hunter that have some health: position at 0x200 and again at 0x210, health at 0x2E4"""
    import numpy as np; r=b''.join([await g.rd(0x9000000+i,0x100000) for i in range(0,0x1000000,0x100000)]); w=np.frombuffer(r,'<f4'); u=np.frombuffer(r,'<u4')
    o=np.arange(0,len(w)-0x100,4); i=o+0x80; h=np.frombuffer(r,'<i2')[(o+0xB9)*2]
    with np.errstate(all='ignore'):
        P=np.stack([w[i],w[i+1],w[i+2]]); Q=np.stack([w[i+4],w[i+5],w[i+6]])
        ok=(abs(P-Q)<60).all(0)&(abs(P)<40000).all(0)&((abs(P)>50).sum(0)>=2)&(u[o]>0x8800000)&(u[o]<0xA000000)&(h>0)&(h<=102)
    return [a for a in (0x9000000+4*int(k) for k in o[ok]) if a!=m]
async def other_weapon(g,x,kind,model,file):
    """in a quest with the Switch Axe: the hunter gets the type, model number and motions of another weapon, whose file is shorter"""
    new=(ROOT/f'build/new_files/{file}.bin').read_bytes(); at=await motion_file(g)
    assert at and len(new)<=(ROOT/'build/new_files/6657.bin').stat().st_size; await g.ws.send('{"event":"cpu.stepping"}'); await asyncio.sleep(.2)
    for k in range(0,len(new),0x10000): await g.wr(at+k,new[k:k+0x10000])
    await g.wr(x+0x1E8,bytes([kind])); await g.wr(x+0x534,struct.pack('<H',model)); await g.wr(x+0x7C4,bytes(4))
    if not await g.u32(x+0x1094): await g.wr(x+0x1094,await g.rd(x+0x1090,4)) # bones of a second blade, which an axe does not load: without them the game stops
    await g.ws.send('{"event":"cpu.resume"}'); await asyncio.sleep(.5)
class Popo:
    """from the save state `popo`: one Popo that is held in its place and direction, the others far away"""
    async def start(s,g,x):
        s.g,s.x=g,x; s.all=await monsters(g,x); here=await g.pos()
        s.o=min([(math.dist(struct.unpack('<3f',await g.rd(k+0x200,12)),here),k) for k in s.all])[1]; s.p=struct.unpack('<3f',await g.rd(s.o+0x200,12)); s.a=await g.rd(s.o+0x1F4,12); return s
    async def place(s,e,q): await s.g.wr(e+0x200,struct.pack('<3ff3f',*q,1,*q))
    async def still(s): # it turns within an attack, and blows then miss it: direction (+0x1F4) and place, in one write, or the buttons come late
        await s.g.wr(s.o+0x1F4,s.a+struct.pack('<3ff3f',*s.p,1,*s.p))
    async def attack(s,*buttons,way=170,look=None,quick=(),side=math.pi/2):
        """the hunter stands before it and presses the buttons as in moves(); returns (motions, [(motion, damage)]). quick: motions whose blows come so fast
        that giving the health back between them would hide some; all of them together may take 100. side: 0 at its head"""
        g,x,o,p=s.g,s.x,s.o,s.p; a=struct.unpack('<H',s.a[:2])[0]/65536*math.tau+side; lost=[]
        q=(p[0]+math.sin(a)*way,p[1]+20,p[2]+math.cos(a)*way); h=int(math.atan2(p[0]-q[0],p[2]-q[2])/math.tau*65536)&0xFFFF; full=101
        for j,e in enumerate(s.all): await s.place(e,p if e==o else (p[0]+2500+400*j,p[1],p[2])) # they knock the hunter down
        await s.still()
        await s.place(x,q); await g.wr(x+0x1F4,struct.pack('<I',h)); await g.wr(x+0x320,struct.pack('<H',h)); await g.wr(x+0x2E4,struct.pack('<h',100))
        await g.wr(o+0x2E4,struct.pack('<h',101)); await asyncio.sleep(.7) # the hunter lands
        async def each(m,t):
            nonlocal full
            await s.still(); v=struct.unpack('<h',await g.rd(o+0x2E4,2))[0]
            if m in quick:
                if v<full: lost.append((m,full-v)); full=v
            elif v<101: full=101; lost.append((m,101-v)); await g.wr(o+0x2E4,struct.pack('<h',101))
            if look: await look(m,t)
        m,_,_=await moves(g,x,*buttons,look=each); return m,lost
async def run(f,port):
    url=f"ws://127.0.0.1:{port}/debugger"
    async with websockets.connect(url,subprotocols=["debugger.ppsspp.org"],max_size=None) as ws: return await f(G(ws,url))
