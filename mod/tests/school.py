# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The quest for the Switch Axe in the training school (mod/src/school.c): twelfth page of "Weapon Usage".
    uv run mod/tests/school.py <port> [axe|sword|both] [picture prefix]
Start from the save state `school`. sword: the long sword's quest is as before; both: that one again after the axe's was loaded."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *
async def f(g):
    what=sys.argv[2] if len(sys.argv)>2 else 'axe'; pre=sys.argv[3] if len(sys.argv)>3 else None; bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    async def shot(n):
        if pre: await g.shot(f'{pre}{n}.png')
    assert await patch(g,True); await files(g); t=ours('axe_records'); gs=await g.u32(0x89CC438)
    async def menu(*b):
        for k in b: await g.press(k); await asyncio.sleep(.6)
    await menu('down','cross')
    if what=='axe':
        await menu(*['right']*11); await shot(1); await menu('right'); await shot(2); await menu('left') # from 12 to 1 and back
        await menu('cross','left'); await shot(3); await menu('cross'); number,kind,model=20019,11,None
    else: await menu(*['right']*3,'cross','left','cross'); number,kind=20011,7
    x=0
    for _ in range(40):
        await asyncio.sleep(.5); r=await g.ask('memory.read',address=0x9A5F220,size=16)
        if 'base64' in r and base64.b64decode(r['base64']).startswith(b'game_task'):
            r=await g.ask('memory.read',address=0x9A4F088,size=4); x=struct.unpack('<I',base64.b64decode(r['base64']))[0] if 'base64' in r else 0
            if 0x8800000<x<0xA000000 and any(await g.rd(x+0x200,12)): break
    check(0x8800000<x<0xA000000,'the quest starts'); await asyncio.sleep(2.5); await shot(4)
    q=await g.u32(gs+0x6AF10); check(q>>16==number,f'its number is {q>>16}'); r=await g.rd(gs+0x30,0x40); print('    lent: kind',r[0x31],'record',struct.unpack_from('<H',r,0x32)[0])
    k=(await g.rd(x+0x1E8,1))[0]; check(k==kind,f'the hunter has weapon type {k}')
    for _ in range(8): # the lesson of the instructor stops the game
        a=await g.rd(gs+0x1C,4); await asyncio.sleep(.3)
        if a!=await g.rd(gs+0x1C,4): break
        await g.press('circle'); await asyncio.sleep(.6)
    await asyncio.sleep(.5)
    m,_,_=await moves(g,x,'triangle','-~2.5','triangle','-~1','circle'); check(len(m)>=(2 if what=='axe' else 1),f'attacks {[hex(v-1400) for v in m]}'); await shot(5)
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
