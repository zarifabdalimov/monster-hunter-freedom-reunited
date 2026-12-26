# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""Real quests of the village chief with a large monster, for the tests that need one (axe_hunt.py).
    uv run mod/tests/hunt.py <port> <quest number> <file.ppst>     from the save state `axe_village`; about 40 seconds
The chief offers the hunter of that save only gathering quests: his first one is taken in his menu, then its number in memory becomes the one
wanted, before the hunter leaves through the gate. The quest itself, its loading, reward and return are those of the game. The state is
made next to the monster, after its scene, with the axe drawn. Quests: 10110 Yian Kut-Ku, 10210 Daimyo Hermitaur, 10312 Basarios."""
import sys,asyncio,os; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
S=asyncio.sleep; now=lambda: asyncio.get_running_loop().time()
CHIEF=(10394,-770,8600); GATE=(11000,20,12400)
async def u16(g,a): return struct.unpack('<H',await g.rd(a,2))[0]
async def to(g,m,p): await g.wr(m+0x200,struct.pack('<3ff3f',*p,1,*p))
async def turn(g,m,a): await g.wr(m+0x1F4,struct.pack('<I',a&0xFFFF)); await g.wr(m+0x320,struct.pack('<H',a&0xFFFF))
async def module(g):
    r=await g.ask('memory.read',address=0x9A5F220,size=16); return base64.b64decode(r['base64']).split(b'\0')[0].decode('latin1') if 'base64' in r else ''
async def hunter(g):
    r=await g.ask('memory.read',address=0x9A4F088,size=4); x=struct.unpack('<I',base64.b64decode(r['base64']))[0] if 'base64' in r else 0
    return x if 0x8800000<x<0xA000000 else 0
async def large(g,kind):
    """the object of the monster: like the hunter, +0x1E8 its kind, +0x29A its area"""
    for a in range(0x9000000,0x9400000,0x100000):
        r=await g.rd(a,0x100400)
        for o in range(0,0x100000,16):
            if r[o+0x1E8]==kind and r[o+0x1E9]==1 and 0x8900000<struct.unpack_from('<I',r,o)[0]<0x8A00000 and all(abs(u-v)<99 for u,v in zip(*(struct.unpack_from('<3f',r,o+d) for d in (0x200,0x210)))) and struct.unpack_from('<h',r,o+0x2E4)[0]>102: return a+o
async def take(g,number):
    """in the village: a quest from the chief, and out of the gate"""
    gs=await g.u32(0x89CC438); x=await g.me(); await to(g,x,CHIEF); await S(.6); await turn(g,x,0x8000); await S(.4); await g.ask('game.speed.set',percent=300)
    for _ in range(60):
        if await u16(g,gs+0x6AF12)==10001: break
        await g.press('cross'); await S(.5)
    else: raise SystemExit('the chief gives no quest')
    await S(1)
    await g.ask('game.speed.set',percent=100); await g.wr(gs+0x6AF12,struct.pack('<H',number)); await to(g,x,GATE); await S(1.2)
    for _ in range(30):
        if await module(g)!='lobby_task.ovl': break
        await g.press('cross'); await S(.3); await g.press('square'); await S(.5) # the chief may still talk
    else: raise SystemExit('the gate does not open')
async def running(g):
    gs=await g.u32(0x89CC438); a=await g.rd(gs+0x1C,4); await S(.2); return a!=await g.rd(gs+0x1C,4)
async def arrive(g):
    """the hunter in the camp, able to walk"""
    x=0
    for _ in range(60):
        await S(.5)
        if await module(g)=='game_task.ovl' and (x:=await hunter(g)) and any(await g.rd(x+0x200,12)) and await u16(g,x+0x29A): break
    await S(3)
    for _ in range(8): await g.press('start'); await S(.5) # the picture of the place
    return x
async def travel(g,m,area,p):
    """through the first exit of the area, pointed at another one (see goto_ore.py)"""
    fn=await g.u32(await g.u32(await g.u32(await g.u32(0x9A4F060)))+0x28); hi,_,lo=struct.unpack('<3I',await g.rd(fn,12))
    ex=await g.u32(((hi&0xFFFF)<<16)+struct.unpack('<h',struct.pack('<H',lo&0xFFFF))[0]+0x30); _,x,y,z,_,h=struct.unpack('<I5f',await g.rd(ex,24))
    await g.wr(ex,struct.pack('<I',area)); await g.wr(ex+0x24,struct.pack('<3f',*p)); end=now()+20
    while await u16(g,m+0x29A)!=area and now()<end: await to(g,m,(x,y+min(h,300),z)); await S(.5)
    assert await u16(g,m+0x29A)==area,'the way to the monster'
async def save(g,path):
    if os.path.exists(path): os.remove(path)
    await g.ask('game.state.save',path=os.path.abspath(path)); size=-1
    for _ in range(40):
        await S(.3); n=os.path.getsize(path) if os.path.exists(path) else 0
        if n==size and n>5e6: return True
        size=n
KIND={10110:6,10210:0x30,10312:0x16}
async def f(g):
    number=int(sys.argv[2]); assert await patch(g,True); await files(g); await take(g,number); m=await arrive(g); gs=await g.u32(0x89CC438)
    k=await large(g,KIND[number]); print('hunter',hex(m),'area',await u16(g,m+0x29A),'monster',k and hex(k),'health',k and await u16(g,k+0x2E4),'area',k and await u16(g,k+0x29A)); assert k
    p=struct.unpack('<3f',await g.rd(k+0x200,12)); await travel(g,m,await u16(g,k+0x29A),(p[0]+600,p[1]+20,p[2]))
    for _ in range(45): # its scene; then the axe comes out
        await g.press('start',3); await S(.3); await g.wr(m+0x2E4,struct.pack('<h',100))
        if (await g.rd(m+0x410,1))[0]&8: break
        await g.press('triangle'); await S(.4)
    ok=bool((await g.rd(m+0x410,1))[0]&8); print('axe drawn',ok); await S(1); await g.press('circle'); await S(2.5) # start may have opened the menu
    return 0 if ok and await save(g,sys.argv[3]) else 1
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
