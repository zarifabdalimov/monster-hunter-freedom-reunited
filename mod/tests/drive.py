"""Helpers for the tests in this folder: memory, buttons, stick and screenshots of a running PPSSPP."""
import asyncio,base64,json,pathlib,struct,sys,math,websockets
import websockets.asyncio.messages; websockets.asyncio.messages.MAX_FRAGMENTS=1<<20
class G:
    def __init__(s,ws): s.ws=ws; s.n=0
    async def ask(s,e,**k):
        s.n+=1; t=str(s.n); await s.ws.send(json.dumps({"event":e,"ticket":t,**k}))
        while True:
            r=json.loads(await asyncio.wait_for(s.ws.recv(),10))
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
    for name,base,src in (("BOOT.BIN",BOOT_BASE,"src"),("overlays/game_task.ovl",0x9A5F200,"src/overlays/game_task"),("overlays/lobby_task.ovl",0x9A5F200,"src/overlays/lobby_task"),("overlays/game_sub.ovl",0x9C19000,"src/overlays/game_sub")):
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
        if not any(0x9E00000<=a<0x9E80000 for a in (r["pc"],r["ra"],*struct.unpack(f"<{sp//4}I",stack[:sp]))): break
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
async def run(f,port):
    async with websockets.connect(f"ws://127.0.0.1:{port}/debugger",subprotocols=["debugger.ppsspp.org"],max_size=None) as ws: return await f(G(ws))
