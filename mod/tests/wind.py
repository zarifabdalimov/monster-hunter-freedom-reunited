# /// script
# requires-python = ">=3.10"
# dependencies = ["websockets", "numpy", "pillow"]
# ///
"""The plants of Pokke in the wind (mod/src/wind.c): what moves and what does not, the way into the house and back, a quest and back. A minute.
    PROFILE=ppsspp-box mod/ppsspp-test.sh build/mhfu-mod.iso "$PWD/build/ppsspp-test/states/axe_village.ppst"
    uv run mod/tests/wind.py <port> [folder for pictures]"""
import sys,asyncio; from village import *; import numpy as np
SCALE=np.array([58921.04,34614.68,77450.19])
async def f(g):
    bad=0; out=sys.argv[2] if len(sys.argv)>2 else None
    def check(ok,text):
        nonlocal bad; bad+=not ok; print('ok  ' if ok else 'FAIL',text,flush=True)
    v=await Village().start(g); bent,rest,clock=ours('bent'),ours('rest'),ours('wind_time'); n=1176
    async def corners(): b=np.frombuffer(await g.rd(bent,20*n),np.uint8).reshape(n,20); return b[:,:4].copy().view('<u2')/512, b[:,8:].copy().view('<f4')*SCALE
    async def sways(where):
        """the farthest that each corner gets from its place in 5 seconds"""
        a=await g.u32(clock); uv,_=await corners(); R=np.frombuffer(await g.rd(rest,28*n),'<f4').reshape(n,7); P=np.array([(await corners(),await asyncio.sleep(.2))[0][1] for _ in range(25)]); t=await g.u32(clock)-a
        D=np.linalg.norm(P-R[:,:3]*SCALE,axis=2); far=D.max(0); check(t>60,f'{where}: the wind blows, {t} frames'); return uv,R,far,P
    uv,R,far,P=await sways('village'); u,w=uv.T; still=R[:,3]==0
    check((far[still]<.05).all() and still.sum()>400,f'{still.sum()} corners stay: roots, trunks, the ground around them')
    check((far[~still]>.0).all() and 5<np.percentile(far,95)<25,f'{(~still).sum()} move, the most {far.max():.1f} units, half of them more than {np.median(far[~still]):.1f}')
    trunk=(u>16.5)&(u<31.5)&(w<31.5); check(trunk.sum()>10 and far[trunk].max()<.05,f'trunks stay, {trunk.sum()} corners')
    grass=(u>32)&(w<15); root=(u>32)&(w>15.7)&(w<16.1)&(u<64)&still; check(far[grass].min()>1 and root.sum()>50,f'grass: tips {far[grass].min():.1f} to {far[grass].max():.1f}, {root.sum()} roots stay')
    g1=np.nonzero(grass)[0]; X=P[:,g1,0]-P[:,g1,0].mean(0); c=np.corrcoef(X.T); check(np.percentile(c,5)<.3,f'not all in step: {np.percentile(c,[5,50,95]).round(2).tolist()}')
    step=np.abs(np.diff(P,axis=0)).max(); check(step<8,f'gently: never more than {step:.1f} units in a fifth of a second')
    if out: await g.shot(out+'/wind_village.png')
    await v.speed(300); await v.through(*HOUSE); await v.through(*DOOR); await v.speed(100); await sways('out of the house')
    await v.speed(300); await v.take(); await v.leave(); a=await g.u32(clock); await asyncio.sleep(1); check(await v.runs() and await g.u32(clock)==a,'a quest: nothing of it')
    await v.abandon(); await v.speed(100); await sways('back from the quest')
    return bad
if __name__=='__main__': sys.exit(asyncio.run(run(f,sys.argv[1])))
