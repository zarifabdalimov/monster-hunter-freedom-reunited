# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""A save state for each weapon: in its quest of the training school, the lesson closed, the hunter ready. Called by mod/play.sh.
    uv run mod/tests/make_saves.py <port> <weapon> <file.ppst> [picture.png]     from the save state `school`
The state of the school gets the code of the last build, and the quest loads its files from the ISO: so the new state is up to date."""
import sys,asyncio,os; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
# the pages of "Weapon Usage" in their order, with the weapon type of the game
PAGES=[('sword',4),('dual',6),('great',0),('long',7),('hammer',2),('horn',8),('lance',3),('gunlance',9),('lightbow',5),('heavybow',1),('bow',10),('axe',11)]
async def f(g):
    name,out=sys.argv[2:4]; page=[n for n,_ in PAGES].index(name); kind=PAGES[page][1]
    assert await patch(g,True); await files(g); gs=await g.u32(0x89CC438)
    async def menu(*b):
        for k in b: await g.press(k); await asyncio.sleep(.6)
    await menu('down','cross',*(['right']*page if page<7 else ['left']*(12-page)),'cross','left','cross'); x=0
    for _ in range(50):
        await asyncio.sleep(.4); r=await g.ask('memory.read',address=0x9A5F220,size=16)
        if 'base64' in r and base64.b64decode(r['base64']).startswith(b'game_task'):
            r=await g.ask('memory.read',address=0x9A4F088,size=4); x=struct.unpack('<I',base64.b64decode(r['base64']))[0] if 'base64' in r else 0
            if 0x8800000<x<0xA000000 and any(await g.rd(x+0x200,12)): break
    else: print('FAIL',name,'the quest does not start'); return 1
    await asyncio.sleep(2.5)
    async def runs():
        a=await g.rd(x+0x90,4); await asyncio.sleep(.35); return a!=await g.rd(x+0x90,4)
    for _ in range(8): # the lesson stops the game
        if await runs(): break
        await g.press('circle'); await asyncio.sleep(.6)
    await asyncio.sleep(1); q=await g.u32(gs+0x6AF10); k=(await g.rd(x+0x1E8,1))[0]; ok=await runs() and k==kind and q>>16==(20008+page)
    if len(sys.argv)>4: await g.shot(sys.argv[4]); await asyncio.sleep(.3)
    if os.path.exists(out): os.remove(out)
    if ok:
        await g.ask('game.state.save',path=out); size=-1
        for _ in range(40):
            await asyncio.sleep(.3); n=os.path.getsize(out) if os.path.exists(out) else 0
            if n==size and n>5e6: break
            size=n
        else: ok=False
    print('ok  ' if ok else 'FAIL',name,f'weapon type {k}, quest {q>>16}',flush=True); return 0 if ok else 1
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
