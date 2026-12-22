import subprocess,re,numpy as np
from PIL import Image
F=np.memmap('gen/frames.bin',np.uint8).reshape(-1,176,256);per=len(F)//3
off={0:1,1:65,2:129,3:193,4:257,5:305}
pal=[np.array([[(c>>s&3)*85 for s in(0,2,4)]for c in open(f'gen/pal{s}.bin','rb').read()],np.uint8)for s in range(3)]
worst=0
for st in range(3):
    t='symbols obj/game.noi\nrun 200\ntap 1\nrun 60\npoke stage %d w1\nwaituntil shown_steps > 1 900\n'%st
    n=0
    for i in range(40):
        if i==26:t+='poke seg_i 11 w1\nwaituntil seg_id == 4 3000 w1\n'
        if i==32:t+='poke lives 9 w1\nwaituntil seg_id == 5 1500 w1\n'
        t+='poke shield 16 w1\npoke lives 5 w1\nhold up+1\nrun 37\nwaituntil vstate != 0 60 w1\nwaituntil vstate == 0 60 w1\nprint seg_id w1\nprint step_n w1\nprint sway w1\nscreenshot shots/v%d_%02d.ppm\n'%(st,i);n+=1
    t+='print lagframes\nprint shown_steps\nprint spawns w1\nprint kills w1\nexpectpace 0\n'
    open('tv.txt','w').write(t);r=subprocess.run(['/root/.devkitsms/bin/smstest','CinderKite.sms','tv.txt'],capture_output=True,text=True).stdout
    v=[int(x) for x in re.findall(r'print: (?:seg_id|step_n|sway) = (\d+)',r)];er=[]
    for i in range(n):
        a,b,c=v[i*3:i*3+3];im=np.array(Image.open('shots/v%d_%02d.ppm'%(st,i)).convert('RGB')).astype(int)
        if b==0:continue
        ref=pal[st][F[st*per+off[a]+b-1]].astype(int);c&=7
        x=im[16:192,8:];y=np.roll(ref,c,1)[:,8:]
        m=(np.abs(x-y).sum(2)>0)&~(y==pal[st][15]).all(2);er.append((round(100*m.mean(),1),a,b))
    print('stage',st,'mismatch incl. sprites: mean %.1f%%'%np.mean([e[0] for e in er]),'max',sorted(er)[-3:]);print([l for l in r.split('\n') if 'FAIL' in l.upper() or 'lagframes' in l or 'shown_steps =' in l or 'fast VRAM' in l or 'spawns' in l or 'kills' in l])
