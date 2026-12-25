# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The Switch Axe (weapon type 11, mod/src/axe.c) in the training quest: model, moves of both modes, morphs, gauge.
    uv run mod/tests/switch_axe.py <port> [axe|sword|all] [folder for pictures]     axe and sword are the two halves, a minute each
Start from the save state `school`, with the ISO that has the files of mod/tools/switch_axe.py. The state holds the old file
table, so the one of the ISO is written over it. This quest lends a sword: its record gets the model of the Switch Axe."""
import sys,asyncio; sys.path.insert(0,str(__import__('pathlib').Path(__file__).resolve().parents[1]/'tools')); from drive import *; import mhdata as M
ROOT=pathlib.Path(__file__).resolve().parents[2]; MODEL,RECORD=507,464 # MOD_AXE_MODEL, file MODEL + 0xD50; record of the lent sword
def table():
    a=M.Data(next(p for p in ROOT.glob('*.iso') if 'Unite' in p.name))
    with open(ROOT/'build/mhfu-mod.iso','rb') as f: f.seek(a.base); return a.decrypt(f.read(0x6840+M.SIZE_BYTES),0)
async def f(g):
    part=sys.argv[2] if len(sys.argv)>2 else 'all'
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
        if len(sys.argv)>3: await g.shot(f'{sys.argv[3]}/{n}.png')
    hands=[] # motion, frame, which hand: 0 left, 1 right, 2 on the back
    async def do(*buttons):
        """press each (a+b together; a@60: at frame 60 of the motion); the motions seen, and how far the hunter is afterwards"""
        seen=[]; p=await g.pos()
        rest=.05 if len(buttons)>9 else .3 # many: as fast as a hand
        async def frame(): return struct.unpack('<f',await g.rd(x+0x90,4))[0]
        now=asyncio.get_running_loop().time
        async def watch(s,rest=9):
            """s seconds, or until the hunter has stood for a while"""
            t=now()+s; last=now()
            while now()<t and now()-last<rest:
                r=await g.rd(x+0x90,0x764); m=struct.unpack_from('<H',r,0x294)[0]; hands.append((m,struct.unpack_from('<f',r)[0],r[0x762]))
                if m>1400: last=now()
                if m>1400 and m not in seen[-1:]: seen.append(m)
                await asyncio.sleep(.015)
        for b in buttons:
            b,_,at=b.partition('@'); end=now()+4
            while at and now()<end and not int(at)<=await frame()<int(at)+16: await watch(.01)
            if 'up' in b: await g.stick(0,1); await watch(.03)
            for on in (True,False): await g.ask('input.buttons.send',buttons={k:on for k in b.split('+') if k!='up'}); await watch(.07 if on else rest)
        await g.stick(0,0); await watch(6,.4); return seen,math.dist(p,await g.pos())
    n=lambda *m: [1400+k for k in m]; sword=lambda: g.rd(x+0x7C5,1); gauge=lambda: g.rd(x+0x1140,2)
    async def full(v=100): await g.wr(x+0x1140,struct.pack('<h',v))
    check((await g.rd(x+0x1E8,1))[0]==11,'it is weapon type 11')
    await shot('back'); await g.press('triangle'); await asyncio.sleep(2.6); await shot('drawn')
    A=((('triangle',),n(1)),(('circle',),n(2)),(('triangle+circle',),n(3)),(('up+triangle',),n(4)),(('triangle','circle@82'),n(1,0xA,2)),
       (('circle','triangle@62'),n(2,3)),(('triangle+circle','circle@58'),n(3,5,6)),(('triangle+circle','triangle@76'),n(3,0xB,1)),(('triangle','triangle@40'),n(1)))
    B=((('triangle',),n(0x14)),(('circle',),n(0x1D)),(('triangle','triangle@60'),n(0x14,0x1A,0x15)),(('triangle','triangle@60','triangle@70'),n(0x14,0x1A,0x15,0x1E,0x14)),
       (('triangle','circle@60'),n(0x14,0x1B,0x1D)),(('circle','circle@44'),n(0x1D,0x20,0x14)),(('triangle+circle',),n(0x16)),(('circle','rtrigger@44'),n(0x1D,0x2B,2)))
    for name,L in (('axe',A),('sword',B)):
        if name=='sword':
            await full(); m,d=await do('rtrigger'); check(m==n(0x28) and (await sword())[0]==1,f'R: sword mode {m}'); await shot('sword')
        for buttons,moves in L if part in (name,'all') else ():
            await full(); m,d=await do(*buttons); check(m==moves,f"{name}: {', '.join(buttons)}: moves {[hex(k-1400) for k in m]}, {d:.0f} away")
    if part!='axe': check((await sword())[0]==0,'R after a rising cut ends in axe mode')
    else: await shot('end'); return bad
    level=lambda b: struct.unpack('<h',b)[0]
    await full(); m,d=await do('up+triangle','rtrigger@50'); check(m==n(4,0x2A,0x14) and (await sword())[0]==1,f'R after a forward chop ends in sword mode {[hex(k-1400) for k in m]}')
    await full(50); await do('triangle'); b=level(await gauge()); check(b==46,f'a cut costs 4 of the gauge, 50 to {b}')
    await full(); m,d=await do('triangle+circle','triangle@84',*['triangle']*16); check(m[:2]==n(0x16,0x17) and m[-1]==n(0x19)[0] and (await sword())[0]==0,f'discharge: stab, shake, blast, axe mode {[hex(k-1400) for k in m]}')
    # as in Portable 3rd the left hand holds it from frame 34 to 110 of the stab, while it shakes, and in the blast until frame 50
    left=lambda m,t: m==1423 or m==1422 and 34<=t<110 or m==1425 and t<50
    H=[h for h in hands if h[0] in n(0x16,0x17,0x19) and min(abs(h[1]-e) for e in (0,34,50,110))>3]; wrong=[h for h in H if h[2]!=(0 if left(*h[:2]) else 1)]
    check(len({h[0] for h in H})==3 and not wrong,f'the left hand holds it for the discharge: {len(H)} looks, wrong {wrong[:3]}')
    await full(); await do('rtrigger'); await full(); m,d=await do(*['triangle+circle']*12); check(set(m)==set(n(0x16)),f'both buttons again and again: stab after stab, as in Portable 3rd {[hex(k-1400) for k in m]}')
    await do('rtrigger')
    await full(5); m,d=await do('rtrigger'); b=level(await gauge()); check(m==n(0x0E,0x29) and 45<=b<=50,f'R with an empty gauge fills it by 40 {[hex(k-1400) for k in m]}, 5 to {b}')
    await shot('end'); return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
