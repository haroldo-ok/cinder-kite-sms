# closed-loop controller-only player: reads RAM to decide, only ever presses buttons
import subprocess,sys,re
skill=sys.argv[1] if len(sys.argv)>1 else 'good'
p=subprocess.Popen(['stdbuf','-oL','/root/.devkitsms/bin/smstest','CinderKite.sms','/dev/stdin'],stdin=subprocess.PIPE,stdout=subprocess.PIPE,text=True,bufsize=1)
S={l.split()[1]:int(l.split()[2],16) for l in open('obj/game.noi') if l.startswith('DEF') and l.split()[1].startswith('_')}
def send(x):p.stdin.write(x+'\n');p.stdin.flush()
def rd(items):
    for a,w in items:send('print 0x%X %s'%(a,w))
    o=[]
    while len(o)<len(items):
        l=p.stdout.readline()
        if not l:raise SystemExit('emulator ended')
        m=re.match(r'print: .* = (-?\d+)',l)
        if m:o.append(int(m.group(1)))
    return o
A=lambda n:S['_'+n]
send('symbols obj/game.noi');send('run 200');send('tap 1')
side=A('side');en=A('en');ob=A('ob');SZ=(A('sh')-en)//4 if A('sh')>en else 20
last=None;frame=0;nshot=0;import random;random.seed(4)
hist=[]
def s8(v):return v-256 if v>127 else v
while frame<40000:
    g=[(A('game_state'),'w1'),(A('stage'),'w1'),(A('seg_id'),'w1'),(A('step_n'),'w1'),(A('px'),'s16'),(A('py'),'s16'),(A('lives'),'w1'),(A('shield'),'w1'),(A('boss_hp'),'w1'),(A('boss_on'),'w1'),(A('lagframes'),'w2'),(A('score_hi'),'w1'),(A('score_lo'),'w2')]+[(side+i,'w1') for i in range(12)]+[(en+i*SZ,'w1') for i in range(4)]+[(en+i*SZ+8+2*j,'s16') for i in range(4) for j in range(3)]
    v=rd(g);gs,st,sg,sn,px,py,lv,sh,bh,bo,lag,hi,lo=v[:13];sd=v[13:25];eon=v[25:29];e=v[29:]
    key=(gs,st,sg if gs==2 else 0)
    if key!=last:
        if last is None or key[:2]!=last[:2] or sg in(4,5):print('frame %d state %d stage %d seg %d lives %d shield %d score %02d%04d lag %d'%(frame,gs,st+1,sg,lv,sh,hi,lo,lag),flush=True);send('screenshot shots/b%02d.ppm'%nshot);nshot+=1
        last=key
    if gs in(3,4):
        send('run 200');send('screenshot shots/bend.ppm');break
    X=px/256;Y=py/256;tx,ty=0,20
    if gs==2:
        if bo:
            tx=(sd[9]-128)*2.6;ty=(sd[10]-96)*2.6+4
        else:
            cand=[(e[i*3+2],e[i*3]/256,e[i*3+1]/256) for i in range(4) if eon[i] and e[i*3+2]>9*256]
            if cand:c=min(cand);tx,ty=c[1],c[2]
        # avoid scenery using the prerendered look-ahead a player can see
        import numpy as np
        if 'SD' not in globals():SD=np.fromfile('gen/side.bin',np.uint8).reshape(3,-1,12)
        off={0:1,1:65,2:129,3:193}
        if sg in off:
            for k in range(1,13):
                if sn+k>64:break
                q=SD[st][off[sg]+sn+k-1].astype(int)
                if q[0]&7:
                    cx,cy=128+X,96+Y
                    if q[0]&4:tx,ty=(q[5]+q[6])/2-128,(q[7]+q[8])/2-96
                    else:
                        for b in ([q[1:5]]+([q[5:9]] if q[0]&2 else [])):
                            if b[1]-b[0]>150:ty=(b[3]+22-96) if b[3]<150 else (b[2]-22-96)
                            elif b[0]-20<cx<b[1]+20:tx=(b[0]-26 if cx<(b[0]+b[1])/2 and b[0]>50 or b[1]>205 else b[1]+26)-128
                    break
    k=[]
    if skill!='idle':
        dz=5
        if tx<X-dz:k.append('left')
        if tx>X+dz:k.append('right')
        if ty<Y-dz:k.append('up')
        if ty>Y+dz:k.append('down')
        if skill=='rough' and random.random()<.35:k=[random.choice(['left','right']),random.choice(['up','down'])]
    if gs==2:k.append('1')
    send('hold '+('+'.join(k) if k else 'none'));send('run 4');frame+=4
send('hold none');send('expectpace 0');send('spmin');p.stdin.close();print(p.stdout.read()[-500:])
