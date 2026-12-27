"""second half of hands.py: the shadow between the fingers, clean outlines, the near hand"""
import sys,cv2,numpy as np; sys.path.insert(0,'/home/claude/up'); from lama import lama
from scipy.interpolate import CubicSpline
S=np.load('/tmp/st.npz'); z,far,near,bn,wall,room=[S[k].astype('f4') for k in('z','far','near','bn','wall','room')]; H,W=z.shape[:2]; rg=np.random.default_rng(9); t=cv2.imread('angel-tidy.png').astype('f4')
G=lambda x,s:cv2.GaussianBlur(x,(0,0),s); mix=lambda x,y,m:x*(1-m[...,None])+y*m[...,None]
def fill(p): m=np.zeros((H,W),'u1'); cv2.fillPoly(m,[np.round(np.asarray(p,float)*16).astype('i4')],255,cv2.LINE_AA,4); return m.astype('f4')/255
def smooth(p,n=500): p=np.array(p,float); p=np.r_[p,p[:1]]; d=np.r_[0,np.cumsum(np.hypot(*np.diff(p,axis=0).T)**.6)]; return CubicSpline(d/d[-1],p,bc_type='periodic')(np.linspace(0,1,n))
def paint(box,m): # LaMa in a box x0,y0,x1,y1
    global z
    x0,y0,x1,y1=box; s=(slice(y0,y1),slice(x0,x1)); o=lama(np.clip(z[s],0,255).astype('u1'),(m[s]>0).astype('u1')*255).astype('f4'); z[s]=mix(z[s],o,np.clip(G((m[s]>0).astype('f4'),.9)*1.4,0,1))
YY,XX=np.mgrid[0:H,0:W].astype('f4')
# ---- behind the fingers lies the palm in shadow: no sixth finger, no holes
P=fill(np.r_[[(2236,842),(2250,843),(2262,840),(2280,836),(2297,831),(2311,831.5),(2326,839),(2341,849),(2353,861)],[(2338,861.5),(2322,855),(2304,855.5),(2285,860),(2268,867),(2257,873),(2251,880),(2253,890),(2250,903),(2243,899),(2237,888),(2235,865)]])
# the tip of the third finger was cut off by a string and left in another light: the finger's own colour
T=fill([(2240,814),(2252,810),(2264,805),(2270,812),(2272,834),(2262,838),(2246,841),(2240,836)]); ref=z[806:830,2280:2305]; q=z[812:836,2244:2262]; d=np.array([ref[...,i].mean()-q[...,i].mean() for i in range(3)],'f4'); yv=np.interp(YY,[806,838],[.55,1.0]); z=mix(z,z+d[None,None]*yv[...,None],G(T,1.5)*.92)
m=np.zeros((H,W),'u1'); cv2.polylines(m,[np.array([(2263,801),(2267,818),(2271,834)],'i4')],False,255,15); cv2.polylines(m,[np.array([(2239,783),(2239,800)],'i4')],False,255,8); paint((2110,700,2440,1000),m)
paint((2110,700,2440,1000),((cv2.dilate((P>.3).astype('u1'),np.ones((3,3)))>0)*255).astype('u1')); lam=z.copy()
n1=G(rg.normal(size=(H,W)).astype('f4'),9); n1/=n1.std(); up=np.interp(XX,[2240,2262,2280,2297,2311,2326,2353],[842,840,836,831,831,839,861]); dep=np.clip((YY-up)/30,0,1); base=z[900:915,2262:2345].reshape(-1,3).mean(0); print('palm',base)
col=base[None,None]*((.84+.18*dep)*(1+.018*n1))[...,None]*np.array([.93,.985,1.02],'f4')+G(rg.normal(size=(H,W)).astype('f4'),1.1)[...,None]*2.4; lft=np.clip((XX-2235)/12,0,1); lft=lft*lft*(3-2*lft); z=mix(z,col,G(P,1.4)*lft)
def clean_edge(mask,reach,boxes): # what shimmers blue along an outline is the old wall: skin from a little further in takes its place
    global z
    inn=(cv2.erode((mask>.98).astype('u1'),np.ones((2*reach+1,)*2))>0).astype('f4'); w=G(inn,reach*.9); f=G(z*inn[...,None],reach*.9)/np.maximum(w,1e-4)[...,None]; blue=np.clip((34-(z[...,2]-z[...,0]))/22,0,1); band=(mask>.02)*(1-inn)*blue*(w>.01)*boxes; z=mix(z,f,np.clip(G(band.astype('f4'),.8)*1.5,0,1)*(mask>.02))
m=np.zeros((H,W),'u1'); cv2.polylines(m,[np.array([(2261,840),(2279,835.),(2299,829)]).astype('i4')],False,255,6); paint((2110,700,2440,1000),m)
# ---- the near hand, four fingers
old=cv2.resize(np.load('/home/claude/art/left.npy'),(W,H),interpolation=cv2.INTER_CUBIC); gone=G((cv2.dilate((old>.02).astype('u1'),np.ones((9,9)))>0).astype('f4')*(XX>1838)*(room>.6),1.); z=mix(z,wall,gone)
bn0=bn; ramp=np.clip((XX-1800)/70,0,1); N=near*ramp; keep=z.copy(); z=bn.copy(); L=np.zeros((H,W),'u1'); cv2.polylines(L,[np.array([(2110,1045),(2121,1066)],'i4')],False,255,7); paint((1880,850,2220,1110),L); Q=fill([(2058,983),(2071,979),(2080,984),(2090,999),(2101,1013),(2103,1020),(2095,1019),(2084,1010),(2070,997)]); k0=z[972:980,2030:2060].reshape(-1,3).mean(0); z=mix(z,k0[None,None]*np.interp(YY,[980,1018],[.96,1.10])[...,None]+0*z,G(Q,1.8))
hand=z; edge=near; z=mix(keep,hand,edge*ramp)
cv2.imwrite(sys.argv[1],np.clip(z,0,255).astype('u1')); nm=np.where(XX>1808,edge,np.clip(old,0,1)); nm=np.clip(nm,0,1); cv2.imwrite(sys.argv[2],(nm*255).astype('u1'))
v=np.clip(z,0,255).astype('u1'); f=lambda x,y,w,h,s:cv2.resize(v[y:y+h,x:x+w],None,fx=s,fy=s,interpolation=cv2.INTER_CUBIC)
cv2.imwrite('/tmp/v1.png',f(2140,710,320,420,4)); cv2.imwrite('/tmp/v2.png',f(1790,850,420,250,4.4))
