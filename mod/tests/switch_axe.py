# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The Switch Axe (weapon type 11, mod/src/axe.c) in the training quest: model, moves of both modes, morphs, gauge.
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
        now=asyncio.get_running_loop().time
        async def watch(s,rest=9):
            """s seconds, or until the hunter has stood for a while"""
            t=now()+s; last=now()
            while now()<t and now()-last<rest:
                m=struct.unpack('<H',await g.rd(x+0x324,2))[0]
                if m>1400: last=now()
                if m>1400 and m not in seen: seen.append(m)
                await asyncio.sleep(.015)
        for b in buttons:
            if 'up' in b: await g.stick(0,1)
            for on in (True,False): await g.ask('input.buttons.send',buttons={k:on for k in b.split('+') if k!='up'}); await watch(.1 if on else .75)
        await g.stick(0,0); await watch(6,.4); return seen,math.dist(p,await g.pos())
    n=lambda *m: [1400+k for k in m]; sword=lambda: g.rd(x+0x7C5,1); gauge=lambda: g.rd(x+0x1140,2)
    async def full(v=100): await g.wr(x+0x1140,struct.pack('<h',v))
    check((await g.rd(x+0x1E8,1))[0]==11,'it is weapon type 11')
    await shot('back'); await g.press('triangle'); await asyncio.sleep(2.6); await shot('drawn')
    A=((('triangle',),n(1)),(('circle',),n(2)),(('triangle+circle',),n(3)),(('up+triangle',),n(4)),(('triangle','triangle'),n(1,3)),
       (('circle','circle','triangle'),n(2,5,0x23,1)),(('circle','circle'),n(2,5,6)))
    B=((('triangle',),n(0x14)),(('circle',),n(0x15)),(('triangle','circle'),n(0x14,0x1A,0x15)),(('triangle','triangle','triangle'),n(0x14,0x1B,0x1D,0x22,0x16)))
    for name,L in (('axe',A),('sword',B)):
        if name=='sword':
            await full(); m,d=await do('rtrigger'); check(m==n(0x28) and (await sword())[0]==1,f'R: sword mode {m}'); await shot('sword')
        for buttons,moves in L:
            await full(); m,d=await do(*buttons); check(m==moves,f"{name}: {', '.join(buttons)}: moves {[hex(k-1400) for k in m]}, {d:.0f} away")
    await full(); a=struct.unpack('<h',await gauge())[0]; await do('triangle'); b=struct.unpack('<h',await gauge())[0]; check(b<a,f'a slash of the sword costs gauge, {a} to {b}')
    await full(); m,d=await do('triangle+circle'); check(m[:1]==n(0x17) and m[-1]==n(0x19)[0] and (await sword())[0]==0,f'discharge ends in axe mode {[hex(k-1400) for k in m]}')
    await full(5); m,d=await do('rtrigger'); check(m==n(0x0E,0x29) and struct.unpack('<h',await gauge())[0]>=60,f'R with an empty gauge fills it {[hex(k-1400) for k in m]}')
    await shot('end'); return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
