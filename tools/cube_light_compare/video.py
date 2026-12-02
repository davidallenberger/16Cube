import numpy as np, sys, subprocess
song, start, dur, out = sys.argv[1], float(sys.argv[2]), float(sys.argv[3]), sys.argv[4]
W,H=1280,720; PW,PH=640,360; FPS=30
def load_cl(name):
    a=np.fromfile(f'{song}_{name}.bin',np.uint8).reshape(-1,10,10,10,3); return np.arange(len(a))/60.0, a
def load_ours(name):
    rec=16**3*3+4;b=np.fromfile(f'{song}_{name}.bin',np.uint8);n=len(b)//rec;b=b[:n*rec].reshape(n,rec)
    return b[:,:4].copy().view(np.float32).ravel(), b[:,4:].reshape(n,16,16,16,3)
panels=[load_cl('cldef'),load_cl('clwb'),load_ours('ours'),load_ours('ours2')]
yaw,pitch=np.radians(35),np.radians(22)
def project(N):
    g=(np.arange(N)/(N-1)-0.5)
    x,y,z=np.meshgrid(g,g,g,indexing='ij')
    X=x*np.cos(yaw)-y*np.sin(yaw); Y=x*np.sin(yaw)+y*np.cos(yaw)
    sx=X; sy=-(z*np.cos(pitch)-Y*np.sin(pitch))
    s=200
    return (PW/2+sx*s).astype(int).ravel(), (PH/2+15+sy*s).astype(int).ravel()
def stamp(r):
    k=int(np.ceil(r)); yy,xx=np.mgrid[-k:k+1,-k:k+1]; d=np.sqrt(xx**2+yy**2)
    return np.clip(r+0.5-d,0,1), k
geo={10:project(10),16:project(16)}; st={10:stamp(6.0),16:stamp(3.8)}
def background(N):
    img=np.zeros((PH,PW,3),np.float32); px,py=geo[N]; m,k=st[N]
    for X,Y in zip(px,py): img[Y-k:Y+k+1,X-k:X+k+1]=np.maximum(img[Y-k:Y+k+1,X-k:X+k+1],(m*18)[...,None])
    return img
bgs={10:background(10),16:background(16)}
def draw(N, frame):
    img=bgs[N].copy(); px,py=geo[N]; m,k=st[N]
    col=frame.reshape(-1,3).astype(np.float32)
    peak=col.max(1); idx=np.nonzero(peak>6)[0]
    col=255*(col/255)**0.6
    for i in idx:
        X,Y=px[i],py[i]; sl=img[Y-k:Y+k+1,X-k:X+k+1]
        np.maximum(sl,m[...,None]*col[i],out=sl)
    return img
p=subprocess.Popen(['ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-s',f'{W}x{H}','-r',str(FPS),'-i','-',
    '-ss',str(start),'-t',str(dur),'-i',f'../pp/{song}.wav','-map','0:v','-map','1:a','-c:v','libx264','-pix_fmt','yuv420p','-crf','20','-c:a','aac','-shortest',out],stdin=subprocess.PIPE)
for f in range(int(dur*FPS)):
    T=start+f/FPS; canvas=np.zeros((H,W,3),np.uint8)
    for j,(t,fr) in enumerate(panels):
        i=min(len(t)-1,int(np.searchsorted(t,T))); N=fr.shape[1]
        img=draw(N,fr[i]); r,c=divmod(j,2)
        canvas[r*PH:(r+1)*PH,c*PW:(c+1)*PW]=np.clip(img,0,255).astype(np.uint8)
    canvas[PH-1:PH+1,:]=60; canvas[:,PW-1:PW+1]=60
    p.stdin.write(canvas.tobytes())
p.stdin.close(); p.wait(); print('done',out)
