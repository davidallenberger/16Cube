import numpy as np, csv, re, sys, warnings
warnings.filterwarnings('ignore')
S=sys.argv[1]; tag=sys.argv[2] if len(sys.argv)>2 else 'ours2'
ref=sys.argv[3] if len(sys.argv)>3 else 'clwb'
def hts(fr):
    w=fr.max(-1).astype(np.float32); NZ=w.shape[-1]; z=np.arange(NZ); tot=w.sum(-1)
    h=(w*z).sum(-1)/np.maximum(tot,1e-6)/(NZ-1); h[tot<1]=np.nan; return h
def act(fr):
    # perceptual activity: share of voxels whose brightness changes by >25% of full per frame
    w=fr.max(-1).astype(np.int16); d=np.abs(np.diff(w,axis=0))>64
    return d.reshape(len(d),-1).mean(1)*60   # voxel flips per second as share of cube
def m(fr):
    h=hts(fr); sw=np.nanstd(h.reshape(len(h),-1),1); mo=np.nanmean(np.abs(np.diff(h,axis=0)).reshape(len(h)-1,-1),1)*60
    return np.nanmean(sw), np.nanmean(mo), act(fr).mean(), (fr.max(-1)>8).reshape(len(fr),-1).mean()
for s in ['levels','sandstorm','laylow','inmyplace']:
    a=np.fromfile(S+f'{s}_{ref}.bin',np.uint8).reshape(-1,10,10,10,3)[::2]
    rec=16**3*3+4;b=np.fromfile(S+f'{s}_{tag}.bin',np.uint8);n=len(b)//rec;fr=b[:n*rec].reshape(n,rec)[:,4:].reshape(n,16,16,16,3)[::2]
    c=np.genfromtxt(S+f'{s}_{ref}.csv',delimiter=',',names=True)
    D=[re.search(r'beat=([\d.]+).*bass=([\d.]+) mid=([\d.]+) treble=([\d.]+)',r['detail']) for r in csv.DictReader(open(S+f'{s}_{tag}.csv'))]
    D=np.array([[float(x) for x in d.groups()] for d in D if d])
    m1=m(a); m2=m(fr)
    print(f"{s:9} CL   swing {m1[0]:.3f} motion {m1[1]:.2f}/s flips {m1[2]:.2f}/s lit {m1[3]:.2f} | beat-on {np.mean(c['beat']>0):.0%} bass {c['b0'].mean():.2f} mid {c['b4'].mean():.2f} treble {c['b7'].mean():.2f}")
    print(f"{'':9} ours swing {m2[0]:.3f} motion {m2[1]:.2f}/s flips {m2[2]:.2f}/s lit {m2[3]:.2f} | beat-on {np.mean(D[:,0]>0):.0%} bass {D[:,1].mean():.2f} mid {D[:,2].mean():.2f} treble {D[:,3].mean():.2f}")
