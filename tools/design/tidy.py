"""what was left of the old strings, seen only since the picture is sharp: smooth outlines, plain wall, plain skin. tidy.py ANGEL2X ORIGINAL2X OUT HAND2X"""
import cv2,sys,numpy as np
from scipy.interpolate import CubicSpline
from scipy import ndimage as nd
im=cv2.imread(sys.argv[1]).astype('f4'); org=cv2.imread(sys.argv[2]).astype('f4'); H,W=im.shape[:2]; rg=np.random.default_rng(5); poly=np.load('/home/claude/art/poly.npy')*2+.5
def fill(p,ss=4): m=np.zeros((H,W),'u1'); cv2.fillPoly(m,[np.round(np.asarray(p)*16).astype('i4')],255,cv2.LINE_AA,4); return m.astype('f4')/255
def curve(p,n=400): p=np.array(p,float); d=np.r_[0,np.cumsum(np.hypot(*np.diff(p,axis=0).T))]; return CubicSpline(d/d[-1],p)(np.linspace(0,1,n))
def field(src,ok,sig): # what is around, seen only where it is sure
    out=None
    for s in sig: a=cv2.GaussianBlur(ok,(0,0),s); b=cv2.GaussianBlur(src*ok[...,None],(0,0),s)/np.maximum(a,1e-6)[...,None]; k=np.clip(a/.15,0,1)[...,None]; out=b if out is None else out*(1-k)+b*k
    return out
X0,Y0,X1,Y1=1750,700,2480,1560; sl=(slice(Y0,Y1),slice(X0,X1)); room=fill(poly)
grain=cv2.GaussianBlur(rg.normal(size=(H,W)).astype('f4'),(0,0),1.2)*2.6+cv2.GaussianBlur(rg.normal(size=(H,W)).astype('f4'),(0,0),3)*4
# ---- the plain wall
L=curve([(2244,895),(2254,918),(2267,948),(2283,978),(2300,1003),(2312,1022),(2316,1045),(2309,1072),(2291,1106),(2270,1138),(2251,1169),(2232,1197),(2213,1225),(2191,1253),(2171,1275),(2148,1295),(2126,1314),(2112,1328)])
PI=curve([(2422,985),(2402,1060),(2381,1125),(2366,1172),(2353,1205),(2337,1255),(2318,1308),(2303,1345),(2284,1398),(2262,1460),(2236,1540)]); arm=fill(np.r_[L,[(2112,1600)],PI[::-1],[(2422,895)]])*np.maximum(room,fill([(2280,1000),(2430,1000),(2410,1060),(2320,1330),(2240,1540),(2200,1400)]))
skin=(cv2.cvtColor(np.clip(im,0,255).astype('u1'),cv2.COLOR_BGR2HSV)[...,1]>62).astype('f4')
near=np.load('/home/claude/art/left.npy'); near=cv2.resize(near,(W,H),interpolation=cv2.INTER_CUBIC); far=cv2.resize(np.load('/home/claude/art/right.npy'),(W,H),interpolation=cv2.INTER_CUBIC)
sure=((nd.binary_erosion(room[sl]>.99,iterations=4))&(nd.binary_dilation((near[sl]>.02)|(far[sl]>.02)|(arm[sl]>.02),iterations=18)==0)).astype('f4'); wall=np.zeros_like(im); wall[sl]=field(im[sl],sure,(60,30,14)); wall[sl]+=grain[sl][...,None]
z=im.copy()
def mix(a,b,m): m=m[...,None]; return a*(1-m)+b*m
def soft(m,s=.9): return cv2.GaussianBlur(m.astype('f4'),(0,0),s)
# ---- the far arm: its own colour, seen between the old strings
A=(arm[sl]>.99); o=org[sl]; g=o.mean(2); med=nd.median_filter(g,(1,61)); clean=A&(np.abs(g-med)<5)&(np.abs(cv2.Sobel(g,cv2.CV_32F,1,0,ksize=3))<9); clean=nd.binary_erosion(clean,iterations=2)&nd.binary_erosion(A,iterations=9); yy,xx=np.mgrid[Y0:Y1,X0:X1]
f=np.zeros_like(im); f[sl]=field(o,clean.astype('f4'),(40,20,9)); f[sl]=cv2.GaussianBlur(f[sl],(0,0),3)+grain[sl][...,None]*.8; cl=cv2.GaussianBlur(rg.normal(size=(H,W)).astype('f4'),(0,0),14); cl/=cl.std(); f*=(1+.022*cl)[...,None]
low=soft((yy>1025).astype('f4'),14); full=np.zeros((H,W),'f4'); full[sl]=low; armm=soft(arm,.8)
band=np.zeros((H,W),'u1'); cv2.polylines(band,[np.round(L*16).astype('i4')],False,255,1,cv2.LINE_AA,4); dist=cv2.distanceTransform(255-(band>60).astype('u1')*255,cv2.DIST_L2,5)
z=mix(z,f,arm*full); out=(1-arm)*room*(1-np.clip(cv2.GaussianBlur((near>.02).astype('f4'),(0,0),2)*3,0,1))
rgn=np.zeros((H,W),'f4'); rgn[sl]=((yy>903)&(dist[sl]<42)).astype('f4'); z=mix(z,wall,soft(rgn*(1-arm),.9)*room)
rgn[sl]=np.clip(1-dist[sl]/9,0,1)*np.clip((yy-905)/20,0,1); z=mix(z,f,rgn*armm); rim=np.exp(-((dist-3)/2.6)**2)*arm*np.clip((np.mgrid[0:H,0:W][0]-900)/40,0,1); z+=rim[...,None]*np.array([20,26,30],'f4')*.8
b2=np.zeros((H,W),'u1'); cv2.polylines(b2,[np.round(PI*16).astype('i4')],False,255,1,cv2.LINE_AA,4); d2=cv2.distanceTransform(255-(b2>60).astype('u1')*255,cv2.DIST_L2,5); yg=np.mgrid[0:H,0:W][0]; z+=(np.exp(-(d2/7.)**2)*armm*np.interp(yg,[1020,1060,1190,1330,1500],[0,1,.9,.45,.2]))[...,None]*np.array([95,75,45],'f4'); z-=(np.exp(-np.maximum(dist,0)/26.)*armm*full)[...,None]*np.array([14,12,9],'f4')
# ---- outlines: wall on one side, what is inside on the other
def edge(pts,inside,wi,wo,ins=True): # inside: a point on that side
    global z
    c=curve(pts); b=np.zeros((H,W),'u1'); cv2.polylines(b,[np.round(c*16).astype('i4')],False,255,1,cv2.LINE_AA,4); d=cv2.distanceTransform(255-(b>60).astype('u1')*255,cv2.DIST_L2,5); t=np.gradient(c,axis=0); x0,y0=np.floor(c.min(0)-wo-4).astype(int); x1,y1=np.ceil(c.max(0)+wo+4).astype(int); q=(slice(y0,y1),slice(x0,x1)); Y,X=np.mgrid[y0:y1,x0:x1]
    i=((X[...,None]-c[:,0])**2+(Y[...,None]-c[:,1])**2).argmin(-1); side=(X-c[i,0])*t[i,1]-(Y-c[i,1])*t[i,0]; j=((c-np.array(inside))**2).sum(1).argmin(); s=np.sign((inside[0]-c[j,0])*t[j,1]-(inside[1]-c[j,1])*t[j,0]); side=side*s/np.maximum(np.hypot(t[i,0],t[i,1]),1e-6); real=((i>0)&(i<len(c)-1)).astype('f4')
    if ins: ok=((side>wi)&(side<wi+14)).astype('f4'); fl=field(z[q],ok,(14,7,4)); z[q]=mix(z[q],fl,soft(((side>-1)&(side<wi))*real,1.2))
    z[q]=mix(z[q],wall[q],np.clip(.5-side/1.6,0,1)*np.clip((wo+side)/4,0,1)*soft(real,2))
edge([(2296,741),(2312,742.5),(2325,748),(2336,761),(2348,778),(2362,795),(2377,812),(2391,830),(2402,850)],(2330,790),8,9)
edge([(1846,934),(1870,924),(1900,911),(1930,898),(1956,891)],(1900,950),0,24,False); edge([(1922,1034),(1945,1027),(1975,1020),(2000,1015.5),(2030,1017),(2062,1028),(2078,1040)],(1990,990),0,17,False)
edge([(2118,946),(2128,962),(2137,980),(2144,1000),(2153,1026),(2162,1050)],(2110,985),0,9,False)
def plug(p,s=1.6): global z; c=np.r_[p,p[:1]]; d=np.r_[0,np.cumsum(np.hypot(*np.diff(c.astype(float),axis=0).T))]; c=CubicSpline(d/d[-1],c,bc_type='periodic')(np.linspace(0,1,200)); z=mix(z,wall-np.array([10,12,14],'f4'),soft(fill(c),s))
plug([(2241,817),(2256,808),(2263,821),(2249,836)]); plug([(2243,846),(2258,841),(2282,839),(2281,856),(2268,866),(2259,878),(2250,884),(2243,868)],2.4); plug([(2106,1024),(2121,1043),(2116,1056),(2109,1046)],1.2)
Y,X=np.mgrid[1255:1346,2296:2330].astype('f4'); q=(slice(1255,1346),slice(2296,2330)); m=np.zeros((H,W),'f4'); m[q]=((X>np.interp(Y,PI[:,1],PI[:,0])+.5)&(X<2326-(Y-1300)*.12)&(Y>1262)&(Y<1341)); z[q]=mix(z[q],cv2.remap(z,X-.41*78,Y+78,cv2.INTER_LINEAR),soft(m,1.1)[q])
# ---- bits of string on the rim of the soundboard: closed along its slope
def tick(x,y,w,h,k=1.41):
    m=np.zeros((H,W),'f4'); q=(slice(y-3,y+h+3),slice(x-3,x+w+3)); Y,X=np.mgrid[y-3:y+h+3,x-3:x+w+3].astype('f4'); u=(X-x+4)/(w+8); a=cv2.remap(z,x-5+0*X,Y+k*(x-5-X),cv2.INTER_LINEAR); b=cv2.remap(z,x+w+5+0*X,Y+k*(x+w+5-X),cv2.INTER_LINEAR); r=a*(1-u[...,None])+b*u[...,None]; m[y:y+h,x:x+w]=1; z[q]=mix(z[q],r,soft(m,1.4)[q])
for t in ((1970,1118,8,30),(2000,1164,11,28),(2037,1216,8,16),(2050,1233,10,26),(2083,1268,10,26),(2104,1300,12,30)): tick(*t)
cv2.imwrite(sys.argv[3],np.clip(z,0,255).astype('u1')); n=np.clip((near-.5)*1.7+.5,0,1); cv2.imwrite(sys.argv[4],(cv2.GaussianBlur(n,(0,0),.6)*255).astype('u1'))
