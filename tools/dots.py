#!/usr/bin/env python3
# The dot theme's pictures (nexthuddot.h), all drawn here: nothing taken from any game, no maker's sign on the car.
#   python tools/dots.py      (needs numpy, Pillow)   -> src/nexthuddotpic.h
import math, os, random
import numpy as np
from PIL import Image, ImageDraw
KEY=(255,0,255)
BODY=dict(hi=(214,216,240),lt=(168,170,208),md=(118,120,166),dk=(74,76,120),dd=(42,44,78))
GL=[(214,244,255),(130,190,226),(66,110,160),(34,56,96)]
OR=[(255,150,60),(214,78,30)]; RED=(232,50,40); YEL=(255,214,60); WHT=(250,250,250); GRY=(150,154,168)
def car(st,lit=True,sig=0):
    """a nameless 90s saloon seen from the front, its left side; st 0 new .. 4 a wreck"""
    L=Image.new('RGB',(100,50),KEY); d=ImageDraw.Draw(L); B=BODY; o=(1,1,1)
    s=lambda pts,dy=0:[(x+6,y+8+dy) for x,y in pts]
    P=lambda pts,c,dy=0:d.polygon(s(pts,dy),fill=c,outline=o)
    Ln=lambda pts,c,w=1:d.line(s(pts),fill=c,width=w)
    r=[0,0,2,4,7][st]                              # the roof sinks
    # the wheels
    d.ellipse([14,28,24,42],fill=(30,30,40) ,outline=o); d.ellipse([17,31,22,39],fill=GRY,outline=o)
    # the side
    P([(2,15),(11,12),(25,12),(38,20),(37,33),(29,35),(27,28),(21,26),(16,29),(10,29),(3,25)],B['md'])
    P([(3,16),(11,13),(25,13),(37,20),(36,23),(24,18),(4,19)],B['lt'])
    Ln([(4,22),(24,24)],B['dk']); Ln([(24,14),(25,27)],B['dd']); Ln([(13,14),(13,26)],B['dd'])
    # the cabin
    P([(9,13),(20,3+r),(34,2+r),(25,13)],GL[2]); Ln([(17,6+r),(17,12)],B['md'],2)
    P([(20,3+r),(24,0+r),(58,0+r),(62,3+r),(34,3+r)],B['hi'])
    P([(25,13),(34,3+r),(61,3+r),(70,12)],GL[2])
    if st<4:
        Ln([(37,4+r),(29,12)],GL[1],3); Ln([(43,4+r),(36,12)],GL[0]); Ln([(57,4+r),(60,11)],GL[1],2)
        P([(42,8+r//2),(48,8+r//2),(49,12),(41,12)],GL[3]); P([(54,8+r//2),(60,8+r//2),(62,12),(54,12)],GL[3])
    # the bonnet, the front wheel, the nose
    d.ellipse([33,30,44,45],fill=(30,30,40) ,outline=o); d.ellipse([36,33,41,42],fill=GRY,outline=o)
    d.rectangle([80,40,88,45],fill=(30,30,40) ,outline=o)
    if st<3:
        P([(25,13),(70,12),(82,20),(38,21)],B['lt']); P([(28,14),(68,13),(73,16),(33,17)],B['hi'])
        Ln([(36,14),(47,20)],B['md']); Ln([(61,13),(70,20)],B['md'])
    else:                                          # the bonnet thrown up, then gone
        P([(25,13),(70,12),(82,20),(38,21)],B['dd'])
        if st==3: P([(27,13),(68,12),(74,-1),(35,1)],B['lt']); P([(33,10),(64,9),(69,1),(39,3)],B['md'])
        else: P([(46,15),(62,14),(66,18),(50,19)],B['md'])
        Ln([(44,17),(52,19),(60,16),(70,18)],GRY,2)
    P([(38,21),(82,20),(84,24),(84,28),(39,29),(37,26)],B['md'])
    P([(37,28),(84,27),(86,31),(85,36),(41,37),(37,33)],B['lt']); Ln([(41,35),(84,34)],B['dk'],2)
    P([(52,22),(70,21),(70,28),(53,28)],B['dd'])
    if st<2:
        for y in (23,25,27): Ln([(54,y),(69,y-1)],GRY)
        Ln([(61,22),(61,27)],WHT)
    lamp=(255,250,214) if lit else GL[1]
    for i,q in enumerate(([(40,23),(50,22),(50,27),(40,28)],[(72,22),(82,22),(83,26),(72,27)])):
        broken=st>=(1 if i==0 else 3)
        P(q,B['dd'] if broken else lamp)
        if broken: Ln([(q[0][0]+2,q[0][1]+2),(q[2][0]-2,q[2][1]-2)],GL[0])
        else: Ln([(q[0][0]+1,q[2][1]-1),(q[2][0]-1,q[2][1]-1)],GL[1])
    for i,q in enumerate(([(40,31),(50,30),(50,33),(41,34)],[(74,30),(84,29),(84,32),(74,33)])):
        on=(sig>>i)&1; P(q,YEL if on else OR[1]);
        if not on: Ln([(q[0][0]+1,q[0][1]+1),(q[1][0]-1,q[1][1]+1)],OR[0])
    P([(56,30),(69,29),(69,34),(56,35)],(40,70,150)); Ln([(58,32),(60,32)],YEL); Ln([(62,32),(63,32)],YEL); Ln([(65,32),(67,32)],YEL)
    P([(70,12),(75,10),(76,14),(72,15)],B['md'])
    R=random.Random(5)
    def crack(cx,cy,n,l,c=WHT):
        for i in range(n):
            a=i*2*math.pi/n+R.random(); x,y=cx,cy
            for k in range(l):
                nx,ny=x+math.cos(a)*2.2+R.uniform(-.8,.8),y+math.sin(a)*1.3+R.uniform(-.5,.5); d.line(s([(x,y),(nx,ny)]),fill=c); x,y=nx,ny
    def dent(cx,cy,w,h): d.ellipse([cx+6-w,cy+8-h,cx+6+w,cy+8+h],fill=B['dk']); d.arc([cx+6-w,cy+8-h,cx+6+w,cy+8+h],20,170,fill=B['hi']); d.line(s([(cx-w+1,cy),(cx+w-2,cy-1)]),fill=B['dd'])
    if st>=1: dent(20,22,4,3); dent(48,17,4,1) if st<3 else None
    if st>=1 and st<4: crack(46,8+r//2,5,2+st)
    if st>=2: dent(9,20,4,3); dent(31,25,3,3); dent(76,24,3,2)
    if st in (2,3): crack(58,8+r//2,6,3); crack(14,9+r//2,4,2)
    if st>=3: Ln([(52,23),(57,27),(62,22),(68,27)],GRY); dent(60,36-3,6,1); d.line(s([(37,33),(30,37)]),fill=B['lt'],width=2)
    if st>=4:
        for i in range(9): x=28+i*5; Ln([(x,12),(x+2,8-R.randint(0,2)),(x+3,12)],GL[0])
        dent(28,4+r,3,1); dent(47,1+r,6,1); dent(52,33,5,2)
    if st>=4: L=L.rotate(-2,resample=0,center=(50,44),fillcolor=KEY)
    return L
def limb(d,p,w,c,o=True):
    if o: d.line(p,fill=(1,1,1),width=w+2,joint='curve')
    d.line(p,fill=c,width=w,joint='curve')
def ball(d,x,y,r,c): d.ellipse([x-r-1,y-r-1,x+r+1,y+r+1],fill=(1,1,1)); d.ellipse([x-r,y-r,x+r,y+r],fill=c)
SKIN=(236,176,124); SK2=(190,122,80); JE=(74,122,206); JE2=(44,74,144); HO=(250,206,40); HO2=(206,140,20)
def fighter(pose,t=0):
    """a 90s kid: a cap the wrong way round, a big yellow hoodie, wide jeans; x, y between the feet; he faces right"""
    L=Image.new('RGB',(60,50),KEY); d=ImageDraw.Draw(L); X=24; Y=46; b=(t%2) if pose=='idle' else 0
    if pose=='kick':
        limb(d,[(X-2,Y-17),(X-3,Y-8),(X-4,Y-2)],6,JE); limb(d,[(X,Y-18),(X+10,Y-21),(X+20,Y-24)],6,JE2); limb(d,[(X+21,Y-26),(X+24,Y-23)],4,WHT)
    else:
        w=3 if pose=='punch' else 0
        limb(d,[(X+1,Y-16),(X+6+w,Y-9),(X+7+w,Y-2)],6,JE2); limb(d,[(X-2,Y-16),(X-6-w,Y-9),(X-7-w,Y-2)],6,JE)
        limb(d,[(X+6+w,Y-1),(X+11+w,Y-1)],3,WHT)
    limb(d,[(X-8 if pose!='kick' else X-5,Y-1),(X-3 if pose!='kick' else X,Y-1)],3,WHT)
    dx=3 if pose=='punch' else -3 if pose=='kick' else 0; T=Y-29+b
    if pose=='punch': limb(d,[(X-4+dx,T+3),(X-10,T+8),(X-6,T+12)],4,HO2)
    d.rounded_rectangle([X-8+dx,T-1,X+7+dx,Y-13+b//2],3,fill=HO,outline=(1,1,1)); d.rectangle([X-7+dx,Y-17,X+6+dx,Y-15],fill=HO2)
    d.rectangle([X-7+dx,T+3,X-5+dx,Y-18],fill=HO2); d.line([X+1+dx,T+2,X+1+dx,T+7],fill=WHT)
    if pose=='idle': limb(d,[(X+5,T+3),(X+10,T+9),(X+14,T+4)],4,HO); ball(d,X+15,T+2,2,SKIN); limb(d,[(X-5,T+4),(X-3,T+10),(X+5,T+8)],4,HO2); ball(d,X+7,T+7,2,SKIN)
    elif pose=='punch': limb(d,[(X+6,T+4),(X+14,T+5),(X+22,T+5)],4,HO); ball(d,X+25,T+5,3,SKIN)
    elif pose=='kick': limb(d,[(X-7,T+4),(X-13,T+7),(X-12,T+1)],4,HO2); ball(d,X-12,T-1,2,SKIN); limb(d,[(X+2,T+4),(X+6,T+9),(X+10,T+5)],4,HO)
    elif pose=='win': limb(d,[(X+6,T+3),(X+10,T-4),(X+8,T-10)],4,HO); ball(d,X+8,T-12,2,SKIN); limb(d,[(X-6,T+4),(X-11,T+9),(X-7,T+13)],4,HO2)
    hx,hy=X+dx,T-6; ball(d,hx,hy,5,SKIN); d.rectangle([hx-5,hy+1,hx-3,hy+4],fill=SK2); d.rectangle([hx-5,hy-6,hx+4,hy-3],fill=RED); d.rectangle([hx-9,hy-3,hx-4,hy-2],fill=(170,30,30)); d.rectangle([hx-3,hy-5,hx-1,hy-4],fill=WHT)
    d.rectangle([hx,hy-1,hx+5,hy],fill=(20,20,40)); d.point([(hx+2,hy-1)],fill=GL[0]); d.line([hx+1,hy+3,hx+3,hy+3],fill=SK2)
    return L
def owner(t):
    """the car's owner on his knees, in tears"""
    L=Image.new('RGB',(40,34),KEY); d=ImageDraw.Draw(L); X=18; Y=31; b=t%2; SU=(150,110,190); S2=(98,66,136)
    limb(d,[(X-4,Y-8),(X+7,Y-2),(X-7,Y-1)],5,S2); d.rounded_rectangle([X-7,Y-19+b,X+6,Y-6],3,fill=SU,outline=(1,1,1)); d.polygon([(X-1,Y-19+b),(X+4,Y-19+b),(X+2,Y-12)],fill=WHT); d.line([X+2,Y-18+b,X+2,Y-12],fill=RED,width=1)
    ball(d,X+2,Y-24+b,5,SKIN); d.pieslice([X-4,Y-31+b,X+8,Y-19+b],180,330,fill=(70,50,40)); d.rectangle([X+3,Y-22+b,X+6,Y-20+b],fill=(120,20,30))
    d.line([X,Y-25+b,X+2,Y-24+b],fill=(20,20,40)); d.line([X+5,Y-24+b,X+7,Y-25+b],fill=(20,20,40))
    limb(d,[(X-5,Y-16+b),(X-9,Y-22+b),(X-5,Y-27+b)],4,SU); ball(d,X-5,Y-27+b,2,SKIN); limb(d,[(X+5,Y-16+b),(X+12,Y-21+b),(X+10,Y-27+b)],4,SU); ball(d,X+9,Y-27+b,2,SKIN)
    TE=(120,210,255)
    for k in range(5):
        q=(k+t)%5; d.point([(X-2-q,Y-24+q*q//3),(X-3-q,Y-23+q*q//3),(X+8+q,Y-24+q*q//3),(X+9+q,Y-23+q*q//3)],fill=TE)
    return L
def spark(t):
    L=Image.new('RGB',(17,17),KEY); d=ImageDraw.Draw(L); x=y=8; r=7; q=[]
    for i in range(16): a=i*math.pi/8+t; R=r if i%2==0 else r*.5; q.append((x+math.cos(a)*R,y+math.sin(a)*R))
    d.polygon(q,fill=(70,240,190)); d.polygon([(x+(a-x)*.62,y+(b-y)*.62) for a,b in q],fill=WHT); return L
G={'0':'01110 10001 10011 10101 11001 10001 01110','1':'00100 01100 00100 00100 00100 00100 01110','2':'01110 10001 00001 00110 01000 10000 11111','3':'11110 00001 00001 01110 00001 00001 11110','4':'00010 00110 01010 10010 11111 00010 00010','5':'11111 10000 11110 00001 00001 10001 01110','6':'00110 01000 10000 11110 10001 10001 01110','7':'11111 00001 00010 00100 01000 01000 01000','8':'01110 10001 10001 01110 10001 10001 01110','9':'01110 10001 10001 01111 00001 00010 01100','.':'0 0 0 0 0 0 1','!':'1 1 1 1 1 0 1','m':'00000 00000 11010 10101 10101 10101 10101','k':'1000 1000 1001 1010 1100 1010 1001'}
AL=dict(A='01110 10001 10001 11111 10001 10001 10001',C='01110 10001 10000 10000 10000 10001 01110',D='11110 10001 10001 10001 10001 10001 11110',E='11111 10000 10000 11110 10000 10000 11111',G='01110 10001 10000 10111 10001 10001 01110',I='111 010 010 010 010 010 111',K='10001 10010 10100 11000 10100 10010 10001',L='10000 10000 10000 10000 10000 10000 11111',M='10001 11011 10101 10101 10001 10001 10001',N='10001 11001 10101 10011 10001 10001 10001',O='01110 10001 10001 10001 10001 10001 01110',P='11110 10001 10001 11110 10000 10000 10000',R='11110 10001 10001 11110 10100 10010 10001',S='01111 10000 10000 01110 00001 00001 11110',T='11111 00100 00100 00100 00100 00100 00100',U='10001 10001 10001 10001 10001 10001 01110',W='10001 10001 10001 10101 10101 11011 10001',Y='10001 10001 01010 00100 00100 00100 00100'); G.update(AL)

pal=[KEY]+[BODY[k] for k in ('dd','dk','md','lt','hi')]   # 1 .. 5: the car's body, in the drive mode's colour
def idx(im):
    a=np.array(im.convert('RGB')); o=np.zeros(a.shape[:2],int)
    for y,x in np.ndindex(o.shape):
        c=tuple(int(v) for v in a[y,x])
        if c not in pal: pal.append(c)
        o[y,x]=pal.index(c)
    return o
P=[]
def add(name,o,ox,oy):
    ys,xs=np.nonzero(o); y0,y1,x0,x1=ys.min(),ys.max()+1,xs.min(),xs.max()+1; P.append((name,o[y0:y1,x0:x1],x0-ox,y0-oy))
for st in range(5):   # + 64 the lamp of the turn signal at the picture's left, 128 at its right, 192 the headlights
    a=car(st,False); o=idx(a); d=lambda im:(np.array(im)!=np.array(a)).any(2); sl,sr,hl=d(car(st,False,1)),d(car(st,False,2)),d(car(st,True))
    add('Car%d'%st,o+64*sl+128*sr+192*(hl&~sl&~sr),6,8)
for n,p,t in (('IdleA','idle',0),('IdleB','idle',1),('Punch','punch',0),('Kick','kick',0),('Win','win',0)): add(n,idx(fighter(p,t)),24,46)
for t in range(5): add('Owner%d'%t,idx(owner(t)),18,31)
add('SparkA',idx(spark(0)),8,8); add('SparkB',idx(spark(.2)),8,8)
assert len(pal)<=64,len(pal)
def rle(o):
    f=o.flatten().tolist(); r=[]; i=0
    while i<len(f):
        n=1
        while i+n<len(f) and f[i+n]==f[i] and n<255: n+=1
        r+=[n,f[i]]; i+=n
    return r
o=['// Generated by tools/dots.py: do not edit.','struct DotPic { short w, h, x, y; const u8 *d; };  // d: runs (how many, the colour; 0 nothing) row by row; x, y: from its place to its top left']
o.append('alignas(8) const Rgb kDotPal[%d] = { %s };'%(len(pal),', '.join('{ %d, %d, %d }'%(c if c!=KEY else (0,0,0)) for c in pal)))
tot=0
for n,a,x,y in P: r=rle(a); tot+=len(r); o.append('alignas(8) const u8 kDot%sD[] = { %s };'%(n,','.join(map(str,r)))); o.append('alignas(8) const DotPic kDot%s = { %d, %d, %d, %d, kDot%sD };'%(n,a.shape[1],a.shape[0],x,y,n))
ch=[c for c in sorted(G) if len(c)==1]   # the figures: 7 rows, bit 4 the left one; n how wide
o.append('struct DotCh { char c; u8 n, r[7]; };'); o.append('alignas(8) const DotCh kDotCh[%d] = { %s };'%(len(ch),', '.join("{ '%s', %d, { %s } }"%(c,len(G[c].split()[0]),', '.join(str(int(r.ljust(5,'0'),2)) for r in G[c].split())) for c in ch)))
f=lambda v:(v/234)**.8*4.4*16   # the road's five steps of light, in 1/16
o.append('alignas(8) const u8 kDotLv[256] = { %s };'%', '.join(str(min(79,round(f(v)))) for v in range(256)))
open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'../src/nexthuddotpic.h'),'w',encoding='utf-8',newline='\n').write('\n'.join(o)+'\n')
print(len(pal),'colours',tot,'bytes',len(P),'pictures')
