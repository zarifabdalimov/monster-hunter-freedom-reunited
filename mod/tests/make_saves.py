# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""A save state for each weapon: in its quest of the training school, the lesson closed, the hunter ready. Called by mod/play.sh.
    uv run mod/tests/make_saves.py <port> <folder> [original] <weapon> [weapon ..]     from the save state `school`
`original`: of the unmodified game, with its own ISO (for film.py)
Writes <weapon>.ppst and a picture. The state of the school gets the code of the last build, and the quest loads its files from the ISO: so the
new state is up to date. Between two weapons the state of the school is loaded again. Everything runs fast, only the end at normal speed."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from village import *
# the pages of "Weapon Usage" in their order, with the weapon type of the game
PAGES=[('sword',4),('dual',6),('great',0),('long',7),('hammer',2),('horn',8),('lance',3),('gunlance',9),('lightbow',5),('heavybow',1),('bow',10),('axe',11)]
ORIGINAL='original' in sys.argv; PAGE_COUNT=11 if ORIGINAL else 12 # the original has no page for the axe
SCHOOL=ROOT/'build/ppsspp-test/states/school.ppst'
async def one(g,name,out,again):
    page=[n for n,_ in PAGES].index(name); kind=PAGES[page][1]; v=await Village().start(g); t=v.now()
    if again:
        await g.wr(0x9A5F220,bytes(16)); await g.ask('game.state.load',path=str(SCHOOL)); await v.until(v.module,10,.1,'the school') # the name comes back with the state
        await asyncio.sleep(.2)
    assert await patch(g,not ORIGINAL); ORIGINAL or await files(g); gs=await v.gs(); await v.speed(300)
    async def menu(*b):
        for k in b: await g.press(k); await asyncio.sleep(.25)
    await menu('down','cross',*(['right']*page if page<7 else ['left']*(PAGE_COUNT-page)),'cross','left','cross')
    async def quest(): return await v.module()=='game_task.ovl' and any(await g.rd(await g.me()+0x200,12)) and await g.me()
    x=await v.until(quest,25,.2)
    if not x: print('FAIL',name,'the quest does not start'); return False
    quiet=0
    for _ in range(40): # the lesson stops the game, some time after the start; it goes on for good when it is closed
        if await v.runs(): quiet+=1
        else: quiet=0; await g.press('circle')
        await asyncio.sleep(.15)
        if quiet>=6: break
    await v.speed(100); await asyncio.sleep(.5); q=await v.quest(); k=(await g.rd(x+0x1E8,1))[0]; ok=bool(await v.runs()) and k==kind and q==20008+page
    if ok: await g.shot(out/f'{name}.png'); await v.save(out/f'{name}.ppst')
    print('ok  ' if ok else 'FAIL',name,f'weapon type {k}, quest {q} ({v.now()-t:.0f} s)',flush=True); return ok
async def f(g):
    out=pathlib.Path(sys.argv[2]); again=False; bad=0
    for name in [a for a in sys.argv[3:] if a!='original']:
        for _ in range(3):
            ok=await one(g,name,out,again); again=True
            if ok: break
        bad+=not ok
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
