#!/usr/bin/env python3
# The gauges' shapes (src/nexthudgauge.h; docs/design/gauges.md) as tables, src/nexthudgshape.h: each pixel's place along its bar
# (0 .. 4095) and how much of it is body, line and teeth, colour zone, rim, and black ground. As NEXTHUD's kMtvBand (nexthudmtv.h).
#   python tools/gauges.py      (needs numpy)
# The car's own red line hides the lower right corner (docs/design/hud-area.md): from row 118 on right of about 266, at row 134 right of 246; and all fades from row 141 on, at the left from 134.
# 0, 1: the angular pair (distance, engine speed); 2, 3: the toothed bars (distance, engine speed); 4, 5: the cards'
import math, os
import numpy as np
W,H,SS=277,160,6
def curve(kind):
    t=np.linspace(0,1,2401)
    if kind<2:  # the angular < >
        y=124-79*t; d=np.abs(y-84.5); R=9; off=(np.sqrt(d*d+R*R)-R)/(math.sqrt(39.5**2+R*R)-R)*10
        x=11+off if kind==0 else 265.5-off
    else:  # bent bars, their corners round
        P={2:[(20.5,108),(11.5,96),(11.5,46)],3:[(51,126),(76,115.5),(240,115.5)],4:[(9.5,116.5),(9.5,27.5)],5:[(266.5,116.5),(266.5,27.5)]}[kind]
        r={2:7,3:10,4:0,5:0}[kind]; P=[np.array(p,float) for p in P]; out=[P[0][None]]; at=P[0]
        lin=lambda a,b:a+(b-a)*np.linspace(0,1,max(int(np.hypot(*(b-a))*8),2))[1:,None]
        for a,b,c in zip(P,P[1:],P[2:]):
            u=(a-b)/np.hypot(*(a-b)); v=(c-b)/np.hypot(*(c-b)); p0,p1=b+u*r,b+v*r; q=np.linspace(0,1,120)[1:,None]
            out+=[lin(at,p0),(1-q)**2*p0+2*q*(1-q)*b+q*q*p1]; at=p1
        pts=np.vstack(out+[lin(at,P[-1])]); x,y=pts[:,0],pts[:,1]
    return np.column_stack([x,y])
frac=lambda r: r/5000 if r<=3000 else .6+(r-3000)/10000
def shape(kind):
    C=curve(kind); seg=np.hypot(*np.diff(C,axis=0).T); S=np.r_[0,np.cumsum(seg)]; L=S[-1]
    T=np.gradient(C,axis=0); T/=np.hypot(*T.T)[:,None]
    N=np.column_stack([-T[:,1],T[:,0]])          # inwards
    if kind==1: N=-N
    if kind in(0,2,4,5): N=N if (N[len(N)//2,0]>0)==(kind<5) else -N
    if kind==3: N=N if N[-1,1]>0 else -N
    pad=17; x0,y0=np.floor(C.min(0)-3).astype(int); x1,y1=np.ceil(C.max(0)+3).astype(int)
    ends=C+N*pad; x0=min(x0,int(ends[:,0].min())); x1=max(x1,int(ends[:,0].max())+1); y0=min(y0,int(ends[:,1].min())); y1=max(y1,int(ends[:,1].max())+1)
    if kind in(0,2,4): x0=6
    if kind in(1,5): x1=271
    x0,y0=max(x0,0),max(y0,0); x1,y1=min(x1,W),min(y1,150); w,h=x1-x0,y1-y0
    gx=(np.arange(w*SS)+.5)/SS+x0; gy=(np.arange(h*SS)+.5)/SS+y0; X,Y=np.meshgrid(gx,gy); Q=np.column_stack([X.ravel(),Y.ravel()])
    I=np.empty(len(Q),int); sub=C[::4]
    for i in range(0,len(Q),20000):
        q=Q[i:i+20000]; I[i:i+20000]=((q[:,None,:]-sub[None])**2).sum(2).argmin(1)*4
    I=np.minimum(I,len(C)-1); D=((Q-C[I])*N[I]).sum(1); al=((Q-C[I])*T[I]).sum(1); s=S[I]+al
    side=kind<2; f=s/L
    big=[frac(i*1000) for i in range(8)] if kind in(1,3,5) else [0,.2,.4,.6,.8,1]
    small=[frac(i*1000+500) for i in range(3)] if kind in(1,3) else []
    z=(frac(5000),frac(6000)) if kind in(1,3,5) else (1.01,1.01)  # the distance: no colours
    wide=(5.5+3.0*np.exp(-((f-.5)/.33)**2)) if side else np.full_like(f,{2:6.0,3:7.0,4:5.0,5:5.0}[kind])
    lw=.75 if side else .95; g0=2.0 if side else 1.5; inr=(f>=0)&(f<=1)
    line=(np.abs(D)<lw)&inr; cut=np.zeros_like(line)
    for lst,tl,tw in((big,4.6 if side else 5.0,.62 if side else .8),(small,3.2 if side else 3.4,.5 if side else .6)):
        for t in lst:
            c=min(max(t*L,tw),L-tw); a=np.abs(s-c)
            line|=(a<tw)&(D>-lw)&(D<tl)&inr; cut|=(a<tw+.75)&(D<tl+.7)
    zw=1.7 if side else 2.0; zg=.9 if side else 1.0
    zone=(f>z[0])&(f<=1)&(D>zg)&(D<zg+zw)&~cut
    body=inr&(D>g0)&(D<g0+wide)&~cut&~((f>z[0]-.01)&(D<zg+zw+.7))
    rim=inr&side&(D>g0+wide+.1)&(D<g0+wide+.8)     # the faint inner rim
    cov=lambda m:(m.reshape(h,SS,w,SS).mean((1,3))*255).round().astype(int)
    pos=(np.clip(f,0,1).reshape(h,SS,w,SS).mean((1,3))*4095).round().astype(int)
    outer=(D<g0+wide+3)&(f>-.06)&(f<1.06) if not side else (D<g0+wide+(14 if kind==1 else 3))
    clr=cov(outer)
    A=[]
    for i in range(8):
        k=min(int(np.searchsorted(S,frac(i*1000)*L)),len(C)-1); p=C[k]+N[k]*(g0+(5.5+3.0*math.exp(-((frac(i*1000)-.5)/.33)**2) if side else 7)+3); A.append((round(p[0]*16),round(p[1]*16)))
    return dict(x=x0,y=y0,w=w,h=h,len=round(L),pos=pos,body=cov(body),line=cov(line),zone=cov(zone),rim=cov(rim),clr=clr,A=A,z=z)
def plus(n=28,q=8):  # the "+" of SPORT+ in the style of NEXTHUD's SPORT picture (white, a red rim and glow, slanted as its letters)
    y,x=np.mgrid[0:n*q,0:n*q]; x=(x+.5)/q-n/2; y=(y+.5)/q-n/2; x=x+y*.21
    box=lambda a,b:np.hypot(np.maximum(np.abs(x)-a,0),np.maximum(np.abs(y)-b,0))
    d=np.minimum(box(6,1.1),box(1.1,6))  # how far from the cross
    sm=lambda v:v.reshape(n,q,n,q).mean((1,3))
    white=sm(np.clip(1.2-d,0,1)); red=sm(np.where(d<2.2,.95,.62*np.exp(-(d-2.2)/1.7))); red[red<.02]=0
    rgb=np.stack([np.maximum(red*250,white*255),np.maximum(red*42,white*250),np.maximum(red*48,white*250)],2).round().astype(int)
    return n,rgb.ravel().tolist(),(sm(np.clip(3.4-d,0,1))*230).round().astype(int).ravel().tolist()
if __name__=='__main__':
    from multiprocessing import Pool
    with Pool(6) as p: R=p.map(shape,range(6))
    o=['// Generated by tools/gauges.py: do not edit.','struct GPix { u16 pos; u8 body, line, zone, rim, clr; };','struct GShape { short x, y, w, h, len, z0, z1; const GPix *px; };']
    for i,r in enumerate(R):
        f=zip(*[r[k].ravel() for k in('pos','body','line','zone','rim','clr')])
        o.append(f'alignas(8) static const GPix kGPix{i}[] = {{'+','.join('{%d,%d,%d,%d,%d,%d}'%t if t[5] else '{0}' for t in f)+'};')
    o.append('alignas(8) static const GShape kGShape[6] = {'+','.join(f"{{{r['x']},{r['y']},{r['w']},{r['h']},{r['len']},{round(r['z'][0]*4095)},{round(r['z'][1]*4095)},kGPix{i}}}" for i,r in enumerate(R))+'};')
    o.append('alignas(8) static const short kGFig[8][2] = {'+','.join('{%d,%d}'%a for a in R[1]['A'])+'}, kGFigB[8] = {'+','.join(str(a[0]) for a in R[3]['A'])+'};')
    n,c,d=plus()
    o.append('alignas(8) static const unsigned char kBanPlusRgb[] = {'+','.join(map(str,c))+'}, kBanPlusDim[] = {'+','.join(map(str,d))+'};')
    o.append('alignas(8) static const BanPic kBanPlus = { %d, %d, kBanPlusRgb, kBanPlusDim };'%(n,n))
    open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','src','nexthudgshape.h'),'w',newline='\n').write('\n'.join(o)+'\n'); print([(r['x'],r['y'],r['w'],r['h'],r['len']) for r in R],R[1]['A'],R[3]['A'])
