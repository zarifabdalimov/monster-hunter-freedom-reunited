# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy"]
# ///
"""Weapons out of the item box in the house, then a quest of the chief, all by buttons: nothing may freeze.
    PROFILE=ppsspp-box mod/ppsspp-test.sh build/mhfu-mod.iso "$PWD/build/ppsspp-test/states/axe_village.ppst"
    uv run mod/tests/item_box.py <port> [weapon ..] [@folder for pictures]
Start from the state `axe_village` (mod/play.sh states), with a profile of its own: the game may save. The hunter wears the Switch Axe there.
The weapons are put on one after the other, with a quest and the way back after each. Without names: dual axe sword axe lance axe.
sets: the Switch Axe and the dual blades become equipment sets, which are then put on by the menu of the sets: axe, dual, axe.
A number is a record of a melee weapon that the hunter does not have: it is written into the box, in place of the first weapon."""
import sys,asyncio; from village import *
# kind and record of what the hunter of the game save has, weapon type, model
WEAPONS={'sword':(5,178,4),'great':(5,28,0),'long':(5,48,7),'lance':(5,512,3),'gunlance':(5,522,9),'dual':(5,246,6),'hammer':(5,99,2),'horn':(5,581,8),
    'gun1':(6,1,None),'gun2':(6,70,None),'bow':(6,116,10),'axe':(5,733,11)}
async def f(g):
    args=sys.argv[2:]; pics=next((a[1:] for a in args if a[0]=='@'),None); names=[a for a in args if a[0]!='@'] or ['dual','axe','sword','axe','lance','axe']; bad=0; before='axe'
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    v=await Village().start(g); t=v.now(); await v.speed(300); assert (await v.worn())==WEAPONS['axe'][:2],'the hunter does not wear the Switch Axe'
    table=ours('axe_records')
    sets=names==['sets']
    if sets: await v.register(0); await v.equip(*WEAPONS['dual'][:2]); await v.register(1); before='dual'; names=['axe','dual','axe']
    for n in names:
        if n.isdigit(): await g.wr(await v.gs()+0x548,struct.pack('<BBH8x',1,5,int(n)))
        kind,record,want=WEAPONS.get(n) or (5,int(n),None); await (v.wear(n=='dual') if sets else v.equip(kind,record)); await v.take(); x=await v.leave(); await asyncio.sleep(1)
        ty=(await g.rd(x+0x1E8,1))[0]; model=struct.unpack('<H',await g.rd(x+0x534,2))[0]
        ok=await v.runs() and await v.worn()==(kind,record) and (want is None or ty==want)
        if kind==5: ok=ok and model==struct.unpack('<H',await g.rd(table+24*record,2))[0]
        # it is drawn, attacks and is put away, so its motions are there, too
        await v.speed(100); a=await g.u32(x+0x410)&8; await g.press('triangle',4); await asyncio.sleep(2.5); b=await g.u32(x+0x410)&8
        m,far,_=await moves(g,x,'triangle'); drawn=not a and b
        if pics: await g.shot(f'{pics}/{before}-{n}{"-set"*sets}.png')
        await g.press('square',4); await asyncio.sleep(2.5); await v.speed(300)
        check(ok and drawn and (m or kind==6) and await v.runs(),f'{"set of the "*sets}{n} after {before}: quest {await v.quest()} runs, type {ty}, model {model}, drawn, attacks {m} ({v.now()-t:.0f} s)')
        await v.abandon(); before=n
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
