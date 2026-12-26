# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The categories of the weapon shop and the smith, and the order of the item box, all by buttons.
    PROFILE=ppsspp-box mod/ppsspp-test.sh "$PWD/build/mhfu-mod.iso" "$PWD/build/ppsspp-test/states/axe_village.ppst"
    uv run mod/tests/menus.py <port> [@folder for pictures] [+file: write the lists there] [=file: compare with the lists of another build]
Every list but that of the axes must have no axe; compared with `file`, the lists of the other weapons must be the same without its axes."""
import sys,asyncio,json; from village import *
SHOP=(11340,-690,9985,0x3A00); SMITH=(11293,-688,9850,0x8000); MENU=0x9B23698
# great sword, long sword, hammer, horn, lance, gunlance, axes, sword, dual blades, guns, bow: without the axes the order that the game has (seen before the change)
ORDER=[(5,28),(5,48),(5,99),(5,581),(5,512),(5,522),(5,733),(5,1164),(5,1218),(5,178),(5,246),(6,1),(6,70),(6,116)]
async def f(g):
    args=sys.argv[2:]; pics,out,old=[next((a[1:] for a in args if a[0]==c),None) for c in '@+=']; v=await Village().start(g); lists={}; bad=0
    def axe(e): return e[0]==5 and (e[1]==733 or e[1]>=1150)
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    async def menu(): return await g.u32(MENU)
    async def state(): m=await menu(); return struct.unpack('<8b',await g.rd(m+0x20,8)) if 0x8800000<m<0xA000000 else None
    async def go(step,key,name):
        for _ in range(12):
            s=await state()
            if s and s[1]==step: return
            await v.keys(key); await asyncio.sleep(.3)
        raise SystemExit(f'FAIL {name}: step {step} not reached, {await state()}')
    for name,place in (('shop',SHOP),('smith',SMITH)):
        await v.put(*place); await asyncio.sleep(1); await go(3,'cross',name); await asyncio.sleep(.5); n=(await state())[7]
        if pics: await g.shot(f'{pics}/{name}.png')
        for k in range(n):
            await go(3,'circle',name)
            for _ in range(9):
                if (await state())[6]==k: break
                await v.keys('down')
            await go(6,'cross',name); await asyncio.sleep(.6); m=await menu(); c=await g.u32(m+0x48); b=await g.rd(m+0x6C,16*c) if c else b''
            lists[f'{name} {k}']=[struct.unpack_from('<2H',b,16*i+10) for i in range(c)]
            if pics: await g.shot(f'{pics}/{name}{k}.png')
        await v.close()
    # the box: weapons of every type in a mixed order, two axes among them, then its Sort (select)
    gs=await v.gs(); await v.through(*HOUSE)
    for k,(kind,n) in enumerate([(6,116),(5,1164),(5,522),(5,48),(6,1),(5,28),(5,178),(5,1218),(5,581),(5,246),(5,99),(5,512),(6,70)]): await g.wr(gs+0x548+12*k,struct.pack('<BBH8x',1,kind,n))
    await v.box(0)
    if pics: await g.shot(f'{pics}/box.png')
    await v.keys('select'); await asyncio.sleep(1)
    if pics: await g.shot(f'{pics}/sorted.png')
    await v.keys('cross'); await asyncio.sleep(1)
    b=await g.rd(gs+0x548,1200); lists['box']=[struct.unpack_from('<BH',b,12*k+1) for k in range(100) if b[12*k] and b[12*k+1]>4]
    print('box',lists['box'])
    print({k:len(x) for k,x in lists.items()}); print({k:[e for e in x if axe(e)] for k,x in lists.items() if any(map(axe,x))})
    for k,x in lists.items():
        if k=='box': check(x==ORDER,f'the axes are together behind the gunlance, the others in the order of the game: {x}')
        else: check(bool(x) and (all(map(axe,x)) if k[-1]=='5' else not any(map(axe,x))),f'{k}: '+('only axes' if k[-1]=='5' else 'no axe'))
    check({'shop 5','smith 5'}<=set(lists),'shop and smith have a sixth category')
    if old:
        for k,x in json.load(open(old)).items():
            if k=='box': continue # ORDER has it
            a=[tuple(e) for e in x if not axe(e)]; check(a==[e for e in lists[k] if not axe(e)],f'{k}: the other weapons as before, {len(a)}')
    if out: json.dump(lists,open(out,'w'))
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
