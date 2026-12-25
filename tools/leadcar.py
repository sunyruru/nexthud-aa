#!/usr/bin/env python3
# The car driving ahead in the floating route guidance (src/nexthudlead.h): a white coupe seen from behind, drawn here from its
# outline points as seen straight from behind (first list of each part) and turned 58 degrees to the right (second); the angles in
# between are made from both, the left turns are the right ones mirrored. No maker's sign: a white disc in a black one, a blank plate.
#   python tools/leadcar.py [picture.png]    (needs numpy, Pillow)   -> src/nexthudleadpic.h, and all the angles as a picture to look at
import os, sys
import math,numpy as np
from PIL import Image,ImageDraw,ImageFilter
AO=(595,770);AK=.75;BO=(190,545)  # the middle of the tail on the ground
def M(l): return [(1190-x,y) for x,y in l]
def E(c,rx,ry): return ('e',c,rx,ry)
BODY=([(595,38),(800,48),(890,66),(938,122),(985,195),(1035,222),(1080,262),(1108,335),(1140,410),(1146,520),(1146,600),(1143,650),(1130,690),(980,695),(850,710),(595,713),(340,710),(210,695),(60,690),(47,650),(44,520),(50,410),(82,335),(110,262),(155,222),(205,195),(252,122),(300,66),(390,48)],
      [(710,13),(900,27),(1000,48),(1085,108),(1165,158),(1285,184),(1348,220),(1368,285),(1362,385),(1250,410),(1000,455),(850,497),(630,545),(420,549),(290,537),(190,515),(92,487),(46,458),(34,440),(29,415),(30,380),(34,340),(42,262),(58,210),(74,176),(220,142),(330,97),(440,56),(560,26)])
P={
 'side':([(1108,335),(1112,350),(1122,370),(1135,400),(1144,430),(1146,520),(1146,600),(1143,650),(1130,690),(1112,560)],[(565,300),(700,292),(900,266),(1330,232),(1365,300),(1360,385),(1250,410),(850,497),(640,543),(600,430)]),
 'rear':([(90,300),(595,300),(1100,300),(1130,450),(1120,640),(595,650),(70,640),(60,450)],[(60,208),(230,200),(392,214),(520,312),(462,505),(300,500),(40,440),(32,340)]),
 'crease':([(70,440),(300,488),(595,498),(890,488),(1120,440),(1090,560),(945,532),(595,524),(245,532),(100,560)],[(33,345),(95,372),(200,396),(320,402),(462,350),(452,470),(335,452),(190,425),(90,402),(34,392)]),
 'roof':([(292,84),(312,60),(595,43),(878,60),(898,84),(595,70)],[(420,60),(560,27),(715,15),(880,29),(705,75),(560,57)]),
 'glass':([(292,88),(595,73),(898,88),(925,140),(950,190),(595,195),(240,190),(265,140)],[(422,62),(560,59),(703,78),(600,118),(478,166),(340,157),(212,146),(330,102)]),
 'sideglass':([(935,170),(925,145),(916,115),(910,95),(915,92),(930,112),(950,150),(968,190),(962,192),(945,184)],[(692,155),(716,118),(800,82),(880,65),(965,63),(1040,86),(1108,138),(1126,180),(910,183),(720,170)]),
 'pillar':([(925,112),(930,112),(950,186),(946,186)],[(868,66),(882,64),(930,182),(912,182)]),
 'spoiler':([(222,234),(330,216),(470,206),(720,206),(860,216),(968,234),(720,221),(470,221)],[(74,166),(125,169),(180,175),(300,195),(345,202),(394,211),(290,207),(165,188)]),
 'diff':([(200,600),(260,558),(595,553),(930,558),(990,600),(1002,645),(1138,645),(1130,692),(980,697),(850,714),(595,717),(340,714),(210,697),(60,692),(50,645),(188,645)],[(38,410),(55,395),(165,420),(292,450),(330,478),(355,512),(626,517),(631,549),(420,553),(300,543),(190,518),(95,490),(60,467),(40,450),(30,432),(33,420)]),
 'skirt':([(1144,640),(1144,630),(1146,625),(1146,630),(1145,640)],[(846,508),(856,482),(1222,402),(1250,412),(1000,464)]),
 'vent':([(1143,420),(1144,425),(1145,440),(1143,436)],[(1216,220),(1238,246),(1252,284),(1236,268)]),
 'mirR':([(1000,216),(1040,214),(1060,234),(1064,256),(1010,236)],[(1130,134),(1186,130),(1194,154),(1180,178),(1136,176)]),
 'mirL':(M([(1000,216),(1040,214),(1060,234),(1064,256),(1010,236)]),[(210,146)]*5),
 'refR':([(1080,508),(1090,497),(1101,508),(1101,642),(1080,642)],[(443,408),(449,403),(456,420),(477,522),(464,520)]),
 'refL':(M([(1080,508),(1090,497),(1101,508),(1101,642),(1080,642)]),[(34,372),(34,370),(35,372),(35,402),(34,402)]),
 'lampR':([(745,314),(850,304),(950,298),(1065,281),(1077,290),(1094,345),(1088,367),(1030,362),(950,340),(860,347),(790,338)],[(268,262),(320,255),(380,251),(540,246),(572,250),(576,268),(532,307),(490,322),(410,320),(360,298),(310,290)]),
 'lampL':(M([(745,314),(850,304),(950,298),(1065,281),(1077,290),(1094,345),(1088,367),(1030,362),(950,340),(860,347),(790,338)]),[(114,240),(106,234),(95,224),(72,206),(61,207),(50,235),(46,253),(60,256),(80,252),(95,252),(106,247)]),
 'plate':([(492,352),(698,352),(698,414),(492,414)],[(133,252),(262,270),(262,320),(128,300)]),
}
LINE={
 'trunk':([(224,234),(228,340),(258,430),(320,460),(595,466),(870,460),(932,430),(962,340),(966,234)],[(76,176),(58,240),(68,300),(108,335),(205,362),(300,370),(342,340),(374,255),(386,214)]),
 'ledR':([(775,325),(860,322),(945,321),(1030,349),(1074,346),(1062,294)],[(284,268),(360,271),(425,303),(492,303),(530,268),(560,256)]),
 'led2R':([(800,318),(860,314),(945,311),(1012,322),(1040,322),(1040,296)],[(300,262),(360,263),(420,281),(470,284),(498,262),(520,254)]),
}
LINE['ledL']=(M(LINE['ledR'][0]),[(110,241),(96,239),(82,240),(62,247),(55,238),(65,214)])
LINE['led2L']=(M(LINE['led2R'][0]),[(108,238),(96,234),(84,232),(72,236),(66,232),(72,214)])
EL={'exh0':(E((348,662),29,29),E((64,460),15,21)),'exh1':(E((418,662),29,29),E((90,468),16,22)),'exh2':(E((772,662),29,29),E((224,508),19,24)),'exh3':(E((842,662),29,29),E((260,518),20,25)),
 'badge':(E((595,270),36,36),E((171,217),21,27)),
 'archR':(E((1126,690),16,60),E((752,462),112,140)),'archF':(E((1126,690),10,40),E((1312,338),66,106)),
 'tireR':(E((1112,704),34,66),E((748,479),102,139)),'rimR':(E((1130,704),1,50),E((756,478),79,116)),
 'tireF':(E((1112,700),20,50),E((1312,344),62,99)),'rimF':(E((1130,700),1,40),E((1318,344),43,81)),
 'tireL':(E((78,704),34,66),E((66,470),18,42))}
TAIL=([(224,224),(595,206),(966,224),(1080,262),(1108,335),(1140,410),(1146,520),(1146,600),(1143,650),(1130,690),(980,695),(850,710),(595,713),(340,710),(210,695),(60,690),(47,650),(44,520),(50,410),(82,335),(110,262)],
      [(76,168),(235,186),(392,208),(580,248),(640,320),(660,400),(652,480),(640,520),(628,535),(620,543),(500,547),(420,549),(290,537),(190,515),(92,487),(46,458),(34,440),(29,415),(30,380),(34,340),(58,210)])
def draw(yaw,S,sig=0,over=False):
    """yaw right +, S px a unit -> RGB, cover, the tail's middle on the ground (px)"""
    if yaw<0: sig=-sig
    rad=math.radians(min(58,abs(yaw))); t=math.sin(rad)/math.sin(math.radians(58)); cu=math.cos(rad)-math.cos(math.radians(58))*t
    SS=max(2,math.ceil(.7/S)); K=S*SS; w,h=1900,760; ox,oy=(620,640); Wd,Hd=int(w*S)*SS,int(h*S)*SS
    def pt(a,b):
        far=max(0.,min(1.,(b[0]-640)/500)); ax=(a[0]-AO[0])*AK*(1-.36*far*min(1,t/.3))
        return ((ax*cu+(b[0]-BO[0])*t*(1-.16*far*(1-t))+ox)*K,((a[1]-AO[1])*AK*(1-t)+(b[1]-BO[1])*t+oy)*K)
    pts=lambda d:[pt(a,b) for a,b in zip(*d)]
    def curve(p,closed=True,n=8):
        q=[];N=len(p)
        for i in range(N if closed else N-1):
            g=(lambda k:p[k%N]) if closed else (lambda k:p[max(0,min(N-1,k))]); a,b,c,d=(np.array(g(i+k)) for k in(-1,0,1,2))
            for j in range(n):
                u=j/n; q.append(tuple(.5*(2*b+(c-a)*u+(2*a-5*b+4*c-d)*u*u+(3*b-a-3*c+d)*u**3)))
        return q if closed else q+[p[-1]]
    im=Image.new('RGB',(Wd,Hd)); mask=Image.new('L',(Wd,Hd)); dm=ImageDraw.Draw(mask); lw=lambda u:max(1,int(round(u*K)))
    def layer(poly,bl=0):
        m=Image.new('L',(Wd,Hd)); ImageDraw.Draw(m).polygon(poly,fill=255); return m.filter(ImageFilter.GaussianBlur(bl*K)) if bl else m
    def soft(poly,c,al,bl,clip):
        m=np.asarray(layer(poly,bl)).astype(float)*al; im.paste(c,(0,0),Image.fromarray(np.minimum(m,np.asarray(clip)).astype('uint8')))
    def sline(p,c,al,wd,bl,clip):
        m=Image.new('L',(Wd,Hd)); ImageDraw.Draw(m).line(p,fill=255,width=lw(wd),joint='curve'); m=np.asarray(m.filter(ImageFilter.GaussianBlur(bl*K))).astype(float)*al
        im.paste(c,(0,0),Image.fromarray(np.minimum(m,np.asarray(clip)).astype('uint8')))
    def grad(clip,stops):
        a=np.asarray(clip); ys=np.where(a.any(1))[0]; y0,y1=ys[0],ys[-1]; u=np.clip((np.arange(Hd)-y0)/max(1,y1-y0),0,1)
        g=np.stack([np.interp(u,[s for s,_ in stops],[c[k] for _,c in stops]) for k in range(3)],1); im.paste(Image.fromarray(np.broadcast_to(g[:,None,:],(Hd,Wd,3)).astype('uint8')),(0,0),clip)
    def ell(k,c,f=1.,both=False):
        a,b=EL[k]; x,y=pt(a[1],b[1]); rx=((a[2]*AK*(1-t)+b[2]*t)*f)*K; ry=((a[3]*AK*(1-t)+b[3]*t)*f)*K; q=(x-rx,y-ry,x+rx,y+ry)
        ImageDraw.Draw(im).ellipse(q,fill=c); both and dm.ellipse(q,fill=255); return x,y,rx,ry
    TIRE=(30,33,40)
    def wheel(a):
        ell('tire'+a,TIRE,1,True); d=ImageDraw.Draw(im); x,y,rx,ry=ell('rim'+a,(84,91,103)); d.ellipse((x-rx*.93,y-ry*.93,x+rx*.93,y+ry*.93),fill=(26,29,35))
        for k in range(10):
            A=2*math.pi*(k//2)/5+(.17 if k%2 else -.17)-math.pi/2; B=2*math.pi*(k//2)/5-math.pi/2; d.line((x+rx*.12*math.cos(B),y+ry*.12*math.sin(B),x+rx*.9*math.cos(A),y+ry*.9*math.sin(A)),fill=(150,158,171),width=lw(8 if a=='R' else 6))
        d.ellipse((x-rx*.17,y-ry*.17,x+rx*.17,y+ry*.17),fill=(150,158,171))
    F=lambda k,c,sm=False:ImageDraw.Draw(im).polygon(curve(pts(P[k])) if sm else pts(P[k]),fill=c)
    ell('tireL',TIRE,1,True)
    if t<.06: ell('tireR',TIRE,1,True)
    body=curve(pts(BODY)); dm.polygon(body,fill=255); bm=layer(body)
    grad(bm,[(0,(236,240,246)),(.30,(226,231,239)),(.42,(206,213,224)),(.62,(172,180,194)),(.85,(142,150,166)),(1,(112,120,136))])
    if t>.3:
        sh=curve([pt((1090,250),b) for b in((575,232),(760,206),(950,200),(1130,196),(1290,206))],False); sline(sh,(252,253,255),.85*t,12,5,bm)
        lo=curve([pt((1120,520),b) for b in((860,440),(1000,400),(1150,366),(1250,346))],False); sline(lo,(198,206,219),.55*t,22,14,bm)
    if t>.33: ell('archF',(12,14,18)); wheel('F')
    F('skirt',(30,33,40)); F('vent',(36,40,48)); F('sideglass',(24,30,40),True); F('pillar',(92,101,117)) if t>.3 else None
    F('roof',(46,52,63)); F('glass',(24,30,41)); gm=layer(pts(P['glass'])); q=pts(P['glass']); mid=lambda a,b,u:(a[0]+(b[0]-a[0])*u,a[1]+(b[1]-a[1])*u)
    soft([q[0],q[1],mid(q[1],q[5],.55),mid(q[0],q[6],.5)],(78,92,114),.75,10,gm)
    tail=curve(pts(TAIL)); dm.polygon(tail,fill=255); tm=layer(tail)
    if t>=.06: ell('archR',(12,14,18))
    grad(tm,[(0,(244,247,251)),(.18,(232,236,243)),(.42,(208,214,225)),(.60,(176,184,198)),(.74,(196,203,215)),(1,(150,158,173))])
    soft(curve(pts(P['crease'])),(136,145,162),.60,11,tm)
    if t>.1: soft(curve([pt((1100,300),b) for b in((560,300),(690,300),(690,540),(600,540),(560,430))]),(134,143,160),.75*t,20,tm)
    if t>=.06:
        a=layer([(0,0)]*3); e=EL['archR']; x,y=pt(e[0][1],e[1][1]); rx,ry=(e[0][2]*AK*(1-t)+e[1][2]*t)*K,(e[0][3]*AK*(1-t)+e[1][3]*t)*K; ImageDraw.Draw(im).ellipse((x-rx,y-ry,x+rx,y+ry),fill=(12,14,18)); wheel('R')
    sline(curve([mid(p,(p[0],p[1]+14*K),1) for p in pts(P['spoiler'])[:6]],False),(255,255,255),.8,8,3,tm)
    bp=pts(BODY); sline(curve(bp[25:]+bp[:5],False),(255,255,255),1.,50,2,bm)  # the roof's edge: black glass cannot be seen on a head-up display
    F('mirR',(112,120,134),True); dm.polygon(curve(pts(P['mirR'])),fill=255)
    if t<.55: F('mirL',(112,120,134),True); dm.polygon(curve(pts(P['mirL'])),fill=255)
    sline(curve(pts(LINE['trunk']),False),(96,105,122),.75,5,1,tm); F('spoiler',(30,33,40)); F('diff',(28,31,37)); F('plate',(168,176,189))
    for k in range(4): x,y,rx,ry=ell(f'exh{k}',(150,158,172)); ImageDraw.Draw(im).ellipse((x-rx*.74,y-ry*.76,x+rx*.74,y+ry*.76),fill=(8,9,11))
    F('refR',(132,18,28)); F('refL',(132,18,28))
    glow=Image.new('RGB',(Wd,Hd)); dg=ImageDraw.Draw(glow); d=ImageDraw.Draw(im)
    for s,k in((-1,'L'),(1,'R')):
        am=sig==s; d.polygon(curve(pts(P['lamp'+k])),fill=(74,8,15)); c=(255,40,38) if not am else (255,170,30)
        for n,wd in(('led',15),('led2',7)): l=curve(pts(LINE[n+k]),False); d.line(l,fill=c,width=lw(wd),joint='curve'); dg.line(l,fill=c,width=lw(wd),joint='curve')
    bf=max(1.,1.9/(27*S)); ell('badge',(10,11,14),bf); ell('badge',(250,252,255),bf*.54)
    gl=np.maximum(np.asarray(glow.filter(ImageFilter.GaussianBlur(8*K))).astype(float)*.55,np.asarray(glow.filter(ImageFilter.GaussianBlur(30*K))).astype(float)*.9)
    m3=np.asarray(mask)[...,None]/255; base=np.asarray(im).astype(float)*m3; rgb=base+gl*(1-base/255)
    r=lambda a:a.reshape(Hd//SS,SS,Wd//SS,SS,-1).mean((1,3)); A,Mk=r(rgb),r(np.asarray(mask).astype(float))[...,0]/255; x=ox*S
    if yaw<0: A,Mk=A[:,::-1],Mk[:,::-1]; x=A.shape[1]-x
    return A/255,Mk,(x,oy*S)
# as pictures of 15 colours: 1..8 the body's greys, 9 the reflectors' red, 10..12 the right lamp dark to bright, 13..15 the left one
S=.1; STEP=58/19
def pictures():
    raw=[]
    for k in range(20):
        y=k*STEP; A,M,o=draw(y,S,0); R=draw(y,S,1)[0]; L=draw(y,S,-1)[0]
        dr=np.abs(R-A).sum(2); dl=np.abs(L-A).sum(2); m=M>.5
        ys,xs=np.where(m); b=(xs.min(),ys.min(),xs.max()+1,ys.max()+1); c=lambda a:a[b[1]:b[3],b[0]:b[2]]
        raw.append((c(A)*255,c(m),c(dr),c(dl),o[0]-b[0],o[1]-b[1]))
    grey=np.concatenate([a[m&(dr<.2)&(dl<.2)&(a[...,0]<a[...,2]*1.25)] for a,m,dr,dl,_,_ in raw])
    q=np.quantile(grey.mean(1),np.linspace(.02,.99,8)); C=np.stack([np.interp(q,[0,255],[0,255])]*3,1)
    for _ in range(30):  # k-means
        n=((grey[:,None]-C[None])**2).sum(2).argmin(1); C=np.stack([grey[n==k].mean(0) if (n==k).any() else C[k] for k in range(8)])
    C=C[np.argsort(C.sum(1))]; C[0]=np.maximum(C[0],6)
    lamp=np.array([(74,8,15),(170,26,28),(255,44,40)],float); red=np.array([(132,18,28)],float); out=[]
    for a,m,dr,dl,ox,oy in raw:
        n=((a[:,:,None]-np.concatenate([C,red])[None,None])**2).sum(3).argmin(2)+1
        for d,at in((dr,10),(dl,13)):
            w=(d>.12)&(a[...,0]>a[...,2]*1.3); n[w]=((a[:,:,None]-lamp[None,None])**2).sum(3).argmin(2)[w]+at
        out.append((n*m,ox,oy))
    return C,red,lamp,out
def main():
    C,red,lamp,out=pictures(); here=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); f=lambda p:'{ %d, %d, %d }'%tuple(int(round(v)) for v in p)
    s='// Generated by tools/leadcar.py: do not edit.\n'
    s+='struct LeadPic { short w, h, ox, oy; const u8 *px; };  // 4 bits a pixel (the left one the high half), each row from a new byte; ox, oy: the tail\'s middle on the ground\n'
    s+='alignas(8) const Rgb kLeadPal[16] = { { 0, 0, 0 }, '+', '.join(f(p) for p in [*C,*red,*lamp,*lamp])+' };\n'
    n=0
    for k,(p,ox,oy) in enumerate(out):
        h,w=p.shape; p=np.pad(p,((0,0),(0,w&1))); b=(p[:,::2]<<4|p[:,1::2]).astype('uint8').tobytes(); n+=len(b)
        s+='alignas(8) const u8 kLead%dD[] = { '%k+','.join(map(str,b))+' };\n'
    s+='alignas(8) const LeadPic kLeadPic[%d] = { '%len(out)+', '.join('{ %d, %d, %d, %d, kLead%dD }'%(p.shape[1],p.shape[0],round(ox),round(oy),k) for k,(p,ox,oy) in enumerate(out))+' };  // 0 .. 58 degrees to the right\n'
    open(os.path.join(here,'src','nexthudleadpic.h'),'w',encoding='utf-8',newline='\n').write(s); print(len(out),'pictures,',n,'bytes')
    if len(sys.argv)>1:
        pal=np.array([(0,0,0),*C,*red,*lamp,*lamp]).round().astype('uint8'); im=Image.new('RGB',(5*170,4*80))
        for k,(p,_,_) in enumerate(out): im.paste(Image.fromarray(pal[p]),(k%5*170,k//5*80))
        im.resize((im.width*2,im.height*2),Image.NEAREST).save(sys.argv[1])
if __name__=='__main__': main()
