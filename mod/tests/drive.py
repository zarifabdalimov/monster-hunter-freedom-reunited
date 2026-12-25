"""Helpers for the tests in this folder: memory, buttons, stick and screenshots of a running PPSSPP."""
import asyncio,base64,json,struct,sys,math,websockets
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
async def run(f,port):
    async with websockets.connect(f"ws://127.0.0.1:{port}/debugger",subprotocols=["debugger.ppsspp.org"],max_size=None) as ws: return await f(G(ws))
