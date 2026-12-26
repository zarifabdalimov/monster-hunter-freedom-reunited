"""The way through the game by buttons, for the tests: from the title into the village, the talk with the chief, the gate, the first area.
Everything here works at any speed of the emulator: it waits for a state of the game, not for a time."""
from drive import *
CHIEF=(10394,-781,8620,0x8000); GATE=(11000,0,12400,0); HOUSE=(10270,-217,11420,0x8000); BOX=(2100,0,1300,0xB000); DOOR=(2410,0,1200) # the last two are in the house
HERBS=10001 # the first quest of the chief, "Mountain Herb Picking": Popo in its first area, 99
class Village:
    async def start(s,g): s.g=g; s.now=asyncio.get_running_loop().time; return s
    async def module(s):
        r=await s.g.ask('memory.read',address=0x9A5F220,size=16); return base64.b64decode(r['base64']).split(b'\0')[0].decode('latin1') if 'base64' in r else ''
    async def gs(s): return await s.g.u32(0x89CC438)
    async def speed(s,n): await s.g.ask('game.speed.set',percent=n)
    async def until(s,what,seconds,each=.2,text=''):
        """waits for `await what()` and returns it; None when the time is over"""
        end=s.now()+seconds
        while s.now()<end:
            try: r=await what()
            except (KeyError,struct.error): r=None # memory that is not there yet
            if r: return r
            await asyncio.sleep(each)
        if text: raise SystemExit(f'FAIL {text}: not after {seconds} seconds')
    async def runs(s):
        """the hunter is there and his motion goes on"""
        x=await s.g.me()
        if not 0x8800000<x<0xA000000 or not any(await s.g.rd(x+0x200,12)): return 0
        a=await s.g.rd(x+0x90,4); await asyncio.sleep(.15); return x if a!=await s.g.rd(x+0x90,4) else 0
    async def talks(s): return await s.g.u32(await s.gs()+0x6B474)&4 # a villager or a menu has the buttons
    async def free(s): return await s.runs() and not await s.talks()
    async def area(s): return struct.unpack('<H',await s.g.rd(await s.g.me()+0x29A,2))[0]
    async def quest(s): return await s.g.u32(await s.gs()+0x6AF10)>>16
    async def put(s,x,y,z,a=None):
        m=await s.g.me()
        for o in (0x200,0x210): await s.g.wr(m+o,struct.pack('<3f',x,y,z))
        if a is not None: await s.g.wr(m+0x1F4,struct.pack('<I',a)); await s.g.wr(m+0x320,struct.pack('<H',a))
    async def load(s):
        """from the start of the game: English, Continue, the first character"""
        async def there():
            if await s.module()=='lobby_task.ovl' and await s.runs(): return 1
            s.n+=1; await s.g.press('start' if s.n%3==0 else 'cross',6)
        s.n=0; await s.until(there,60,.5,'the village'); await asyncio.sleep(1)
    async def take(s,number=HERBS):
        """talks to the chief until he gives the first quest"""
        await s.put(*CHIEF); await asyncio.sleep(.6); talked=0; end=s.now()+60
        while s.now()<end:
            t=await s.talks(); talked|=t
            if talked and not t and await s.quest()==number: return # the first talk in a new village ends without a quest
            await s.g.press('cross',6); await asyncio.sleep(.5)
        raise SystemExit('FAIL the chief gives no quest')
    async def leave(s):
        """out of the gate; returns the hunter in the quest"""
        async def there():
            if await s.module()=='game_task.ovl': return await s.runs()
            if await s.module()=='lobby_task.ovl' and await s.runs(): await s.put(*GATE); await asyncio.sleep(.3); await s.g.press('square',6); await asyncio.sleep(.4)
        return await s.until(there,40,.3,'the quest')
    async def worn(s): return struct.unpack('<BBH',await s.g.rd(await s.gs()+0x60,4))[1:] # kind (5 all but bowguns and bows, which are 6), record
    async def through(s,*place):
        """a door with square"""
        here=await s.area()
        async def there():
            if await s.area()!=here: return await s.free()
            if await s.free(): await s.put(*place); await asyncio.sleep(.4); await s.g.press('square',6); await asyncio.sleep(.5)
        await s.until(there,20,.2,'the other side of the door'); await asyncio.sleep(.5)
    async def keys(s,*keys):
        for k in keys: await s.g.press(k,4); await asyncio.sleep(.35)
    async def box(s,row):
        """at the item box: Change Equipment, then this row: 0 Change Equipment, 1 Equipment Set, 3 Reg Curr Equip"""
        await s.put(*BOX); await asyncio.sleep(.5); await s.keys('square'); await asyncio.sleep(.5); await s.keys('down','down','down','cross',*['down']*row,'cross'); await asyncio.sleep(.6)
    async def close(s):
        await asyncio.sleep(1)
        for _ in range(8):
            if not await s.talks(): return
            await s.keys('circle'); await asyncio.sleep(.3)
    async def register(s,n):
        """what the hunter wears becomes set n (0-19)"""
        await s.through(*HOUSE); await s.box(3); await s.keys(*['right']*n,'cross','left','cross'); await s.close(); await s.through(*DOOR)
    async def wear(s,n):
        """puts on set n"""
        await s.through(*HOUSE); await s.box(1); await s.keys(*['right']*n,'cross'); await s.keys('cross'); await s.close(); await s.through(*DOOR)
    async def equip(s,kind,record):
        """into the house, the weapon out of the box and on, back to the village: all by buttons"""
        await s.through(*HOUSE); g=s.g; b=await g.rd(await s.gs()+0x548,1200); n=next((k for k in range(100) if b[12*k]==1 and struct.unpack_from('<BH',b,12*k+1)==(kind,record)),None)
        assert n is not None,f'no weapon {kind}, {record} in the box'; assert all(b[12*k] for k in range(n)),'a gap in the box: the page of the menu has one, too'
        for _ in range(3):
            await s.box(0); await s.keys(*['down']*(n//10),*['right']*(n%10),'cross'); await s.keys('cross'); await s.close()
            if await s.worn()==(kind,record): break
        else: raise SystemExit(f'FAIL the box does not give {kind}, {record}: {await s.worn()}')
        await s.through(*DOOR)
    async def abandon(s):
        """gives the quest up in the menu and does not save; back in the village"""
        g=s.g
        async def key(*keys):
            for k in keys: await g.press(k,4); await asyncio.sleep(.4)
        await key('start','right','down','down','down','down','cross','left','cross') # Abandon Quest; the answer starts at No
        async def there():
            if await s.module()=='lobby_task.ovl' and await s.free(): return 1
            if not await g.me(): await key('right','cross') # "Would you like to save?" No
        await s.until(there,40,.3,'the village after the quest'); await asyncio.sleep(1)
    async def exit(s,to):
        """into the next area, by the first exit of this one (see goto_ore.py)"""
        g=s.g; here=await s.area(); fn=await g.u32(await g.u32(await g.u32(await g.u32(0x9A4F060)))+0x28); hi,_,lo=struct.unpack('<3I',await g.rd(fn,12))
        ex=await g.u32(((hi&0xFFFF)<<16)+struct.unpack('<h',struct.pack('<H',lo&0xFFFF))[0]+0x30); lead,x,y,z,_,h=struct.unpack('<I5f',await g.rd(ex,24)); assert lead==to,f'this exit leads to {lead}'
        async def there():
            if await s.area()!=here: return await s.runs()
            await s.put(x,y+min(h,1000),z); await asyncio.sleep(.4)
        await s.until(there,30,.3,f'area {to}'); await asyncio.sleep(1)
    async def save(s,path):
        """a save state; it is written a moment later, first beside the old one"""
        import os; path=pathlib.Path(path).resolve(); new=path.with_suffix('.new'); new.unlink(missing_ok=True); s.size=-1
        async def done():
            n=new.stat().st_size if new.exists() else 0; ok=n==s.size and n>5e6; s.size=n; return ok
        await s.g.ask('game.state.save',path=str(new)); await s.until(done,15,.3,f'the state {path.name}'); os.replace(new,path)
