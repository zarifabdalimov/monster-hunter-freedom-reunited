# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The Switch Axe of Portable 3rd as the hunter's weapon, in the training quest: model, moves, combos, travel.
    uv run mod/tests/switch_axe.py <port> [folder for pictures]
Start from the save state `school`, with the ISO that has the files of mod/tools/switch_axe.py. The state holds the old file
table, so the one of the ISO is written over it. This quest lends a sword: its record gets the model of the Switch Axe."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; import mhdata as M
ROOT=pathlib.Path(__file__).resolve().parents[2]; MODEL,RECORD=507,464 # MOD_AXE_MODEL, file MODEL + 0xD50; record of the lent sword
def table():
    a=M.Data(next(p for p in ROOT.glob('*.iso') if 'Unite' in p.name))
    with open(ROOT/'build/mhfu-mod.iso','rb') as f: f.seek(a.base); return a.decrypt(f.read(0x6840+M.SIZE_BYTES),0)
async def f(g):
    bad=0
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text)
    h=table(); assert await patch(g,True); q=await g.u32(0x89CC434)
    await g.wr(q+0x2AC0,h[:0x6840]); await g.wr(q+0x1140,h[0x6840:]); await g.wr(0x8959FCC+24*RECORD,struct.pack('<H',MODEL))
    for b in ('cross','cross','left','cross'): await g.press(b); await asyncio.sleep(1.1)
    await asyncio.sleep(10); await g.press('circle'); await asyncio.sleep(1.5)
    x=await g.me(); a=await g.rd(x+0x90,4); await asyncio.sleep(.2); check(a!=await g.rd(x+0x90,4),'the quest runs')
    want=(ROOT/f'build/new_files/{MODEL+0xD50}.bin').read_bytes()[0x20:0x60]; ptr=await g.u32(x+0xF60)
    check(ptr>>24 in (8,9) and await g.rd(ptr,64)==want,'the hunter holds the model of the Switch Axe')
    async def shot(n):
        if len(sys.argv)>2: await g.shot(f'{sys.argv[2]}/{n}.png')
    async def do(*buttons):
        """press each (a+b together), a second apart; the motions seen, and how far the hunter is afterwards"""
        seen=[]; p=await g.pos()
        async def watch(s):
            t=asyncio.get_running_loop().time()+s
            while asyncio.get_running_loop().time()<t:
                m=struct.unpack('<H',await g.rd(x+0x324,2))[0]
                if m>1400 and m not in seen: seen.append(m)
                await asyncio.sleep(.015)
        for b in buttons:
            for on in (True,False): await g.ask('input.buttons.send',buttons={k:on for k in b.split('+')}); await watch(.1 if on else .9)
        await watch(2.4); return seen,math.dist(p,await g.pos())
    await shot('back'); await g.press('triangle'); await asyncio.sleep(2.6); await shot('drawn')
    for buttons,moves,least in ((('triangle',),[1401],60),(('circle',),[1405],0),(('triangle+circle',),[1403],150),
                                (('triangle','triangle+circle'),[1401,1410,1403],100),(('circle','triangle'),[1405,1416,1407],0)):
        m,d=await do(*buttons); check(m==moves and d>=least,f"{', '.join(buttons)}: moves {m}, {d:.0f} away")
    await shot('end'); return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
