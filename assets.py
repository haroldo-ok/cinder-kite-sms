# sprites/title/font/tables/music -> banks 2..6 and gen/tables.c
import numpy as np
from PIL import Image,ImageDraw,ImageFont
def planar(t):
    o=bytearray()
    for y in range(8):
        for p in range(4):o.append(sum(((int(t[y,x])>>p)&1)<<(7-x) for x in range(8)))
    return bytes(o)
d=np.fromfile('gen/spr.bin',np.uint8);o=0;fr=[]
for l in open('gen/spr.txt'):
    t,w,h=l.split();w=int(w);h=int(h);a=d[o:o+w*h].reshape(h,w);o+=w*h
    b=b'';m=0;k=0
    for r in range(h//16):
        for c in range(w//8):
            q=a[r*16:r*16+16,c*8:c*8+8];b+=planar(q[:8])+planar(q[8:]);m|=(1<<k) if q.any() else 0;k+=1
    fr.append((t,w//8,h//16,b,m))
banks=[bytearray() for _ in range(5)] # 2,3,4 sprites 5 music/static 6 title
tab=[];cur=0;static=b''
for t,w,h,b,m in fr:
    if t=='ship' or t[0]=='e':
        if len(banks[cur])+len(b)>16384:cur+=1
        tab.append((2+cur,0x8000+len(banks[cur]),w,h,m));banks[cur]+=b
    else:static+=b
assert cur<3 and len(static)==32*32
# reticle (2 frames, 8x16) + font
ret=np.zeros((2,16,8),np.uint8)
for i,n in enumerate((8,6)):
    a=(8-n)//2;b=a+n-1
    for x in range(a,b+1):
        for y in range(a,b+1):
            e=(x in(a,b))or(y in(a,b));mid=a+n//2-1<=x<=a+n//2 or a+n//2-1<=y<=a+n//2
            if e and not mid:ret[i,y+4,x]=8 if i==0 else 11
for i in range(2):static+=planar(ret[i,:8])+planar(ret[i,8:])
G={'A':'7C C6 C6 FE C6 C6 C6','B':'FC C6 C6 FC C6 C6 FC','C':'7E C0 C0 C0 C0 C0 7E','D':'FC C6 C6 C6 C6 C6 FC','E':'FE C0 C0 F8 C0 C0 FE','F':'FE C0 C0 F8 C0 C0 C0','G':'7E C0 C0 CE C6 C6 7E','H':'C6 C6 C6 FE C6 C6 C6','I':'7E 18 18 18 18 18 7E','J':'1E 06 06 06 06 C6 7C','K':'C6 CC D8 F0 D8 CC C6','L':'C0 C0 C0 C0 C0 C0 FE','M':'C6 EE FE D6 C6 C6 C6','N':'C6 E6 F6 DE CE C6 C6','O':'7C C6 C6 C6 C6 C6 7C','P':'FC C6 C6 FC C0 C0 C0','Q':'7C C6 C6 C6 D6 CC 76','R':'FC C6 C6 FC D8 CC C6','S':'7E C0 C0 7C 06 06 FC','T':'7E 18 18 18 18 18 18','U':'C6 C6 C6 C6 C6 C6 7C','V':'C6 C6 C6 C6 6C 38 10','W':'C6 C6 C6 D6 FE EE C6','X':'C6 6C 38 38 38 6C C6','Y':'66 66 66 3C 18 18 18','Z':'FE 0C 18 30 60 C0 FE',
'0':'7C CE DE F6 E6 C6 7C','1':'18 38 18 18 18 18 7E','2':'7C C6 06 3C 60 C0 FE','3':'7C 06 06 3C 06 06 7C','4':'CC CC CC FE 0C 0C 0C','5':'FE C0 FC 06 06 C6 7C','6':'7C C0 C0 FC C6 C6 7C','7':'FE 06 0C 18 30 30 30','8':'7C C6 C6 7C C6 C6 7C','9':'7C C6 C6 7E 06 06 7C','.':'00 00 00 00 00 18 18','-':'00 00 00 7E 00 00 00','!':'18 18 18 18 18 00 18',':':'00 18 18 00 18 18 00','%':'C6 CC 18 30 60 CC 8C'}
order=' ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-!:%'
font=b''
for ch in order:
    t=np.zeros((8,8),np.uint8)
    if ch!=' ':
        for y,v in enumerate(G[ch].split()):
            for x in range(8):
                if int(v,16)>>(7-x)&1:t[y,x]=4 if y<3 else 11 if y<5 else 10
    font+=planar(t)
def bar(n,c1,c2):
    t=np.zeros((8,8),np.uint8);t[1:7,:7]=2
    for x in range(n):t[1:3,x]=c1;t[3:7,x]=c2
    return planar(t)
for b in(bar(0,0,0),bar(3,11,10),bar(7,11,10),bar(3,8,7),bar(7,8,7)):font+=b
t=np.zeros((8,8),np.uint8);t[1,3:5]=11;t[2,2:6]=10;t[3,1:7]=11;t[4,0:8]=10;t[5,3:5]=8;font+=planar(t) # life icon
assert len(font)==48*32,len(font)//32
# title
b=np.fromfile('gen/title.bin',np.uint8);tp=b[-16:];im=b[:-16].reshape(192,256);dic={};tt=b'';mp=[]
for y in range(24):
    for x in range(32):
        q=im[y*8:y*8+8,x*8:x*8+8];hit=None
        for f in range(4):
            k=(q[::-1] if f&2 else q);k=(k[:,::-1] if f&1 else k).tobytes()
            if k in dic:hit=dic[k]|f<<9;break
        if hit is None:hit=dic[q.tobytes()]=len(dic);tt+=planar(q)
        mp.append(hit)
print('title tiles',len(dic));assert len(dic)<=400
banks[4]+=tt+np.array(mp,'<u2').tobytes()
# ---- music: 3 voices + drums, written here from scratch ----
def tone(n):return max(1,min(1023,round(3579545/32/(440*2**((n-69)/12)))))
def song(bpmf,lead,arp,bass,drum,loop=True):
    N=len(lead);out=bytearray(b'\x01' if loop else b'');regs={};wait=0;ev=[]
    st=[None]*3;age=[99]*3;dr=None;da=99
    frames=[]
    for r in range(N):
        for i,tr in enumerate((lead,arp,bass)):
            v=tr[r%len(tr)]
            if v is not None:st[i]=v;age[i]=0
        c=drum[r%len(drum)]
        if c!='.':dr=c;da=0
        for f in range(bpmf):
            w={}
            for i in range(3):
                n=st[i]
                if n is None or n==0:w['v%d'%i]=15;continue
                a=age[i]
                if i==0:vol=3 if a<6 else 5 if a<18 else 7;
                elif i==1:vol=min(12,6+a//3)
                else:vol=3 if a<8 else 5 if a<16 else 8
                p=tone(n)
                if i==0 and a>14 and (a//4)&1:p+=1
                w['t%d'%i]=p;w['v%d'%i]=vol;age[i]+=1
            if dr:
                nv={'k':[2,5,9,15],'s':[2,4,6,8,10,12,15],'h':[8,12,15]}[dr];w['n']={'k':6,'s':5,'h':4}[dr];w['v3']=nv[min(da,len(nv)-1)];da+=1
            frames.append(w)
    regs={'v3':None}
    def flushwait(n):
        while n>0:
            k=min(n,8);out.append(0x38+k-1);n-=k
    pend=0
    for w in frames:
        o=bytearray()
        for i in range(3):
            if 't%d'%i in w and regs.get('t%d'%i)!=w['t%d'%i]:
                p=w['t%d'%i];regs['t%d'%i]=p;o+=bytes([0x80|i<<5|p&15,0x40|p>>4])
        if 'n' in w and (regs.get('n')!=w['n']):regs['n']=w['n'];o.append(0xE0|w['n'])
        for i in range(4):
            v=w.get('v%d'%i)
            if v is not None and regs.get('v%d'%i)!=v:regs['v%d'%i]=v;o.append(0x90|i<<5|v)
        if o:
            flushwait(pend);pend=0;out+=o
        pend+=1
    flushwait(pend);out.append(0);return bytes(out)
def comp(s): # PSGlib substring packing
    out=bytearray();i=0;lit=[]
    while i<len(s):
        best=0;bo=0
        for L in(51,40,30,22,16,12,9,7,5):
            if i+L<len(s):
                k=bytes(out).find(s[i:i+L])
                while k>=0 and any(x in ref for x in range(k,k+L)):k=bytes(out).find(s[i:i+L],k+1)
                if k>=0:best=L;bo=k;break
        if best and 1 not in s[i:i+best] and 0 not in s[i:i+best]:
            for z in range(3):ref.add(len(out)+z)
            out+=bytes([0x08+best-4,bo&255,bo>>8]);i+=best
        else:out.append(s[i]);i+=1
    return bytes(out)
R=None
def seq(s,base=0):
    o=[];names={'c':0,'d':2,'e':4,'f':5,'g':7,'a':9,'b':11}
    for t in s.split():
        if t=='.':o.append(None)
        elif t=='-':o.append(0)
        else:
            n=names[t[0]]+(1 if '#' in t else -1 if t[1]=='f' and len(t)>2 else 0);o.append(12*(int(t[-1])+1)+n+base)
    return o
def arps(ch,pat):return [12*(c[1]+1)+c[0][p%len(c[0])]+12*(p//len(c[0])) for c in ch for p in pat]
def basses(ch,pat,o=2):return [(12*(o+1)+c[0][0]%12+x) if x is not None else None for c in ch for x in pat]
Am=((9,12,16),3);F=((5,9,12),4);Gm=((7,10,14),4);C=((0,4,7),4);Dm=((2,5,9),4);E=((4,8,11),4);G=((7,11,14),4);Bf=((10,14,17),3);Em=((4,7,11),4);Cm=((0,3,7),4);Af=((8,12,15),3);Fm=((5,8,12),4);Fs=((6,9,13),4);D=((2,6,9),4);Bm=((11,14,18),3)
H=None
songs=[]
# title: slow, open fifths
songs.append(song(9,seq("d5 . . . a4 . . c5 . . b4 . g4 . . . e4 . . . g4 . a4 . . . . . . . . . f5 . . . e5 . . c5 . . d5 . a4 . . . g4 . a4 . c5 . e5 . d5 . . . . . - ."),arps([Dm,G,C,Dm,Bf,F,Gm,Dm],[0,1,2,3,2,1,4,2]),basses([Dm,G,C,Dm,Bf,F,Gm,Dm],[0,H,H,H,7,H,12,H]),"k.h.s.h."))
# salt meridian: driving
songs.append(song(7,seq("e5 . . d5 . . b4 . c5 . . b4 . . g4 . a4 . . b4 . . d5 . e5 . . . . . . . g5 . . f#5 . . d5 . e5 . . d5 . . b4 . c5 . b4 . a4 . g4 . b4 . . . . . . . "
 "b4 . e5 . g5 . . f#5 . . e5 . d5 . . . c5 . e5 . a5 . . g5 . . f#5 . d5 . . . g5 . . . f#5 . e5 . d5 . . . e5 . c5 . b4 . . c5 . . d5 . e5 . . . - . . ."),arps([Em,C,Am,Em,G,D,Am,Em]*2,[0,2,1,2,3,2,1,2]*1),basses([Em,C,Am,Em,G,D,Am,Em]*2,[0,H,0,12,H,0,12,0]),"k.h.s.hhk.k.s.h."))
# spindle yard: cool, syncopated
songs.append(song(6,seq("c5 . . . . . ef5 . . . d5 . . . bf4 . c5 . . . g4 . . . . . . . . . . . af4 . . . . . c5 . . . bf4 . . . g4 . f4 . . . g4 . . . . . . . - . . . "
 "g5 . . ef5 . . c5 . d5 . . bf4 . . g4 . af4 . c5 . ef5 . . . d5 . . . . . . . f5 . . d5 . . c5 . bf4 . . c5 . . d5 . c5 . . . . . . . . . . . - . . ."),arps([Cm,Bf,Cm,Cm,Af,Gm,Fm,Gm]*2,[0,3,2,3,1,3,2,4]),basses([Cm,Bf,Cm,Cm,Af,Gm,Fm,Gm]*2,[0,H,H,0,H,H,10,12]),"k..hs..hk.khs..."))
# kiln trench: heavy
songs.append(song(6,seq("f#4 . f#4 . a4 . f#4 . c#5 . . . b4 . a4 . b4 . b4 . d5 . b4 . a4 . . . g#4 . . . f#4 . f#4 . a4 . c#5 . f#5 . . . e5 . c#5 . d5 . c#5 . b4 . a4 . g#4 . b4 . c#5 . . . "),arps([Fs,Fs,Bm,E,Fs,D,Bm,Fs],[0,1,2,1,3,1,2,1]),basses([Fs,Fs,Bm,E,Fs,D,Bm,Fs],[0,0,H,0,0,H,12,10]),"k.hks.h.k.kks.sh"))
# boss: urgent chromatic
songs.append(song(5,seq("d5 . . ef5 . . d5 . a4 . . . . . . . d5 . . ef5 . . f5 . e5 . . . . . . . g5 . . f5 . . ef5 . d5 . . c5 . . bf4 . a4 . bf4 . b4 . c5 . c#5 . . . . . . . "),arps([Dm,Dm,Gm,Bf,Dm,Dm,Af,E],[0,2,1,3,0,2,1,4]),basses([Dm,Dm,Gm,Bf,Dm,Dm,Af,E],[0,12,0,12,0,12,1,12]),"k.k.s.k.k.kks.ss"))
# stage clear (no loop)
songs.append(song(7,seq("d5 . f5 . a5 . . g5 . e5 . . f#5 . . . . . . . . . - ."),arps([Dm,G,D],[0,1,2,3,2,1,2,3]),basses([Dm,G,D],[0,H,H,0,H,H,H,H]),"k...s..."+"k...s..."+"k.......",False))
def sfx(fs): # list of dict per frame, chans 2,3
    o=bytearray();
    for w in fs:
        if 't' in w:p=w['t'];o+=bytes([0xC0|p&15,0x40|p>>4])
        if 'v' in w:o.append(0xD0|w['v'])
        if 'n' in w:o.append(0xE0|w['n'])
        if 'nv' in w:o.append(0xF0|w['nv'])
        o.append(0x38)
    o+=bytes([0xDF,0xFF,0x38,0]);return bytes(o)
fx=[sfx([{'t':90+i*28,'v':4+i} for i in range(7)]), # shot
 sfx([{'n':5 if i<4 else 6,'nv':min(15,1+i),'v':15} for i in range(14)]), # boom
 sfx([{'t':700+(i&1)*160,'v':2+i//2,'n':6,'nv':2+i//2} for i in range(14)]), # hurt
 sfx([{'t':[220,176,147,110][i//3],'v':3+i%3*2} for i in range(12)]), # pickup/gate
 sfx([{'t':120,'v':8+i*2} for i in range(3)]), # clank
 sfx([{'n':6 if i<16 else 5,'nv':min(15,i//4),'t':900-i*18,'v':min(15,2+i//3)} for i in range(44)]), # bomb
 sfx([{'t':300 if i//5&1 else 240,'v':4} for i in range(40)])] # warning
mus=bytearray(static+font);mt=[]
raw=[]
for s in songs:
    ref=set();c=comp(s);mt.append(0x8000+len(mus));mus+=c;raw.append(len(c))
xt=[]
for f in fx:xt.append(0x8000+len(mus));mus+=f
print('music bytes',raw,'bank5',len(mus));assert len(mus)<=16384
banks[3]+=mus
blob=b''.join(bytes(b)+b'\xff'*(16384-len(b)) for b in banks);assert len(blob)==5*16384
open('gen/data.bin','wb').write(blob+open('gen/reel.bin','rb').read())
# ---- tables ----
P=[0,0,21,42,63,1,3,7,15,20,40,61,33,54,8,27]
def arr(t,n,v,per=16):return 'const %s %s[%d]={%s};\n'%(t,n,len(v),','.join(map(str,v)))
s='typedef unsigned char u8;typedef unsigned int u16;\n'
s+=arr('u8','f_bank',[t[0] for t in tab])+arr('u16','f_addr',[t[1] for t in tab])+arr('u8','f_w',[t[2] for t in tab])+arr('u8','f_h',[t[3] for t in tab])+arr('u8','f_mask',[t[4] for t in tab])
s+=arr('u8','spr_pal',P)+arr('u8','title_pal',list(tp))+'const u8 stage_pal[3][16]={'+','.join('{'+','.join(map(str,open(f'gen/pal{i}.bin','rb').read()))+'}' for i in range(3))+'};\n'
tt2=[]
for a in range(16):
    for b_ in range(16):
        for p in range(4):x=a>>p&1;y=b_>>p&1;tt2+=[255*(x^y),255*x]
s+=arr('u8','ttab',tt2)
Z=[4+i*.5 for i in range(96)];S=[round(128*5/z) for z in Z];s+=arr('u8','scale',S)
px=[5,8,11,14,17,22,27,33];s+=arr('u8','zsize',[3*min(range(8),key=lambda k:abs(px[k]-33*5/z)) for z in Z])
s+=arr('u16','qsq',[(i*i)//4 for i in range(300)])
s+=arr('u16','song_ptr',mt)+arr('u16','sfx_ptr',xt)+'const u16 title_ntiles=%d;\n'%len(dic)
open('gen/tables.c','w').write(s)
