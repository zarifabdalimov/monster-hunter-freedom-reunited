# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The damage of the Switch Axe next to that of a long sword: same attack (70, as weapons of the first rarity have it in both), same sharpness (yellow),
same held Popo. The same hunter gets the type and the motions of the other weapon.
    uv run mod/tests/axe_damage.py <port> axe|sword
Start from the save state `popo`. For each way to attack: blows, damage, seconds from the first motion to the last, damage per second."""
import sys,asyncio; from drive import *
AXE=((0,'axe: chop','triangle'),(0,'axe: slashes','circle','triangle@62','circle@60'),
     (1,'sword: cuts','triangle','triangle@60','triangle@60'),(1,'sword: rising cut, cut','circle','circle@44','triangle@44'),(1,'sword: discharge','triangle+circle','triangle@84','triangle*24'))
SWORD=((0,'cut','triangle'),(0,'cuts and stabs, as fast as they go','triangle*40'),(0,'the same with circle','circle*40'),
       (0,'spirit slashes','rtrigger','rtrigger@62','rtrigger@46'),(0,'spirit slashes, roundslash','rtrigger','rtrigger@62','rtrigger@46','rtrigger*8@96'))
async def f(g):
    assert await patch(g,True); x=await g.me(); popo=await Popo().start(g,x); sword=sys.argv[2]=='sword'; gs=await g.u32(0x89CC438)
    if sword: await other_weapon(g,x,7,15,3404)
    await g.press('circle'); await asyncio.sleep(1)
    for mode,name,*keys in SWORD if sword else AXE:
        best=None
        for _ in range(3): # the Popo can push the hunter
            if not await g.u32(x+0x410)&8: await g.press('triangle'); await asyncio.sleep(2.8)
            await g.wr(x+0x1140,struct.pack('<h',0 if sword and 'spirit' not in name else 100)) # a full gauge makes the long sword stronger
            if not sword and (await g.rd(x+0x7C5,1))[0]!=mode: await g.press('rtrigger'); await asyncio.sleep(2.6); await g.wr(x+0x1140,struct.pack('<h',100))
            await g.wr(x+0x10F2,struct.pack('<h',149)); await g.wr(x+0x5F2,b'\2'); T=[]
            if sword: await g.wr(x+0x7C4,bytes(4)) # no level yet
            async def look(m,t):
                if m>1400: T.append(await g.u32(gs+0x1C))
            await g.ask('game.speed.set',percent=60); m,lost=await popo.attack(*keys,way=230 if sword else 170,look=look); d=sum(v for _,v in lost); s=(T[-1]-T[0])/30 if T else 9; await g.ask('game.speed.set',percent=100)
            if not best or d>best[0]: best=(d,s,[k-1400 for k in m],[v for _,v in lost])
        d,s,m,v=best; print(f'{name:30} {len(v)} blows {d:4} damage in {s:4.1f} s: {d/max(s,.1):4.0f} a second   {v} motions {m}; attack {(await g.rd(x+0x420,1))[0]}, sharpness {(await g.rd(x+0x5F2,1))[0]}',flush=True)
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
