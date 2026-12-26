# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""A save state of Portable 3rd for each weapon: in a quest, the hunter ready. Called by mod/play.sh.
    uv run mod/tests/make_saves_p3.py <port> <weapon> <file.ppst> [picture.png]     from the save state `p3_gate_axe`
The weapon that the hunter wears is changed at the gate, before the quest loads its files."""
import sys,asyncio,os; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
# kind of the record, weapon type in the quest
KINDS={'sword':(6,1),'dual':(16,11),'great':(5,0),'long':(12,7),'hammer':(7,2),'horn':(17,12),'lance':(8,3),'gunlance':(14,9),'lightbow':(11,6),'heavybow':(9,4),'bow':(15,10),'axe':(13,8)}
HUNTER=0x9541310; WORN=0x9B48A46; MODULE=0x9C57CA0 # the name of the module: game_task in a quest
async def f(g):
    name,out=sys.argv[2:4]; kind,want=KINDS[name]; now=asyncio.get_running_loop().time
    c=b''.join([await g.rd(0x8800000+j*0x200000,0x200000) for j in range(12)]); j=-1 # every copy of the axe's record {1, 13, 1}
    while (j:=c.find(b'\x01\x0d\x01\x00',j+1))>=0:
        if c[j+4:j+12].count(0)>=6: await g.wr(0x8800000+j,struct.pack('<BBH',1,kind,1))
    await g.wr(WORN,bytes([kind]))
    async def quest(): r=await g.ask('memory.read',address=MODULE,size=9); return 'base64' in r and base64.b64decode(r['base64'])==b'game_task'
    async def alive(): # the hunter stands frozen while the scene of the start runs
        a=await g.rd(HUNTER+0xF74,4); await asyncio.sleep(.3); b=await g.rd(HUNTER+0xF74,4); await asyncio.sleep(.3); return a!=b!=await g.rd(HUNTER+0xF74,4)
    async def look(): r=await g.rd(HUNTER,0x190); return struct.unpack_from('<H',r,0x18E)[0],r[0x62]
    await g.press('square',12); await asyncio.sleep(2); await g.ask('game.speed.set',percent=300); end=now()+40; m=ty=0
    while now()<end:
        await g.press('start',12); await asyncio.sleep(.2); await g.press('cross',12); await asyncio.sleep(.3); m,ty=await look()
        if ty==want and await quest() and any(await g.rd(HUNTER+0x80,12)) and await alive(): break
    await g.ask('game.speed.set',percent=100); await asyncio.sleep(2)
    m,ty=await look(); ok=ty==want and await quest() and await alive()
    if len(sys.argv)>4: await g.shot(sys.argv[4]); await asyncio.sleep(.3)
    if os.path.exists(out): os.remove(out)
    if ok:
        await g.ask('game.state.save',path=out); size=-1
        for _ in range(40):
            await asyncio.sleep(.3); n=os.path.getsize(out) if os.path.exists(out) else 0
            if n==size and n>5e6: break
            size=n
        else: ok=False
    print('ok  ' if ok else 'FAIL','Portable 3rd:',name,f'weapon type {ty}, motion {m}',flush=True); return 0 if ok else 1
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
