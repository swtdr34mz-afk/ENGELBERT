"""both hands anew: drawn as in the owner's second, sharper picture, the strings before them taken away by an inpainting network (LaMa), four fingers in front, thumb and four behind.
hands.py TIDY2X SECOND2X(part, from 1720,600) FIRST2X OUT HAND2X      (needs big-lama.pt)"""
import sys,cv2,numpy as np; sys.path.insert(0,'/home/claude/up'); from lama import lama
from scipy.interpolate import CubicSpline
t=cv2.imread(sys.argv[1]).astype('f4'); H,W=t.shape[:2]; b=t.copy(); q=cv2.imread(sys.argv[2]).astype('f4'); OX,OY=1720,600; b[OY:OY+q.shape[0],OX:OX+q.shape[1]]=q; a=cv2.imread(sys.argv[3]).astype('f4'); rg=np.random.default_rng(7)
G=lambda x,s:cv2.GaussianBlur(x,(0,0),s); mix=lambda x,y,m:x*(1-m[...,None])+y*m[...,None]
def smooth(p,closed=False,n=900):
    p=np.array(p,float); p=np.r_[p,p[:1]] if closed else p; d=np.r_[0,np.cumsum(np.hypot(*np.diff(p,axis=0).T)**.6)]; return CubicSpline(d/d[-1],p,bc_type='periodic' if closed else 'not-a-knot')(np.linspace(0,1,n))
def fill(p): m=np.zeros((H*2,W*2),'u1')[:0] if 0 else np.zeros((H,W),'u1'); cv2.fillPoly(m,[np.round(np.asarray(p)*16).astype('i4')],255,cv2.LINE_AA,4); return m.astype('f4')/255
def lines(L):
    m=np.zeros((H,W),'u1')
    for w,*p in L: cv2.polylines(m,[np.round(np.array(p,float)*16).astype('i4')],False,255,int(w),cv2.LINE_8,4)
    return m
# ---- where the old strings cross skin
FAR=lines([(15,(2278,728),(2277,745),(2276,765),(2273,790),(2270,815),(2268,840),(2264,872)),(13,(2262,832),(2262,870),(2261,890),(2260,930),(2255,960)),(13,(2256,900),(2252,950)),(19,(2322,725),(2322,760),(2323,800),(2325,850),(2325,900),(2323,960),(2321,1030),(2318,1118),(2316,1160),(2314,1220)),(14,(2312,1215),(2311,1330)),
 (14,(2388,790),(2389,824)),(16,(2380,806),(2378,860),(2374,900),(2371,940),(2368,980),(2366,1030),(2364,1112)),(10,(2362,955),(2361,1112)),(11,(2350,1038),(2348,1120),(2344,1222)),(9,(2236,760),(2235,787)),(13,(2223,812),(2220,850),(2218,890)),(12,(2240,834),(2240,880),(2241,925)),(12,(2290,880),(2287,900),(2287,960),(2285,1005)),
 (15,(2280,1060),(2278,1115),(2274,1160),(2272,1240),(2272,1300),(2270,1400),(2269,1470)),(12,(2250,1150),(2247,1180),(2244,1260),(2244,1340)),(12,(2250,1330),(2248,1480)),(17,(2229,1180),(2228,1200),(2227,1250),(2225,1330),(2223,1400),(2220,1480)),(12,(2215,1390),(2215,1480)),(10,(2283,1320),(2283,1410)),(15,(2183,1240),(2183,1280),(2182,1330),(2179,1400),(2176,1470)),(13,(2147,1285),(2145,1340),(2147,1400)),(10,(2186,806),(2185,826)),(12,(2199,772),(2199,790)),(12,(2239,808),(2238,842))])
cv2.ellipse(FAR,(2389,853),(9,11),0,0,360,255,-1); cv2.circle(FAR,(2290,886),7,255,-1); cv2.circle(FAR,(2287,1094),7,255,-1); cv2.line(FAR,(2288,1088),(2278,1112),255,8)
NEAR=lines([(9,(2110,1044),(2121,1066)),(8,(2072,981),(2066,992))]); cv2.fillPoly(NEAR,[np.array([(2064,986),(2078,979),(2086,996),(2099,1012),(2098,1019),(2088,1018),(2070,1001)])],255)
# ---- their outlines
nk=t.copy(); farC=smooth([(2178.5,800),(2181,788),(2189,780.5),(2201,780.5),(2213,784),(2222,783),(2232,779),(2237,776),(2237.5,768),(2237,760),(2241,756),(2250,750),(2264,743.5),(2278,740),(2294,739.5),(2308,741),(2320,744),(2330,750.5),(2342,763),(2356,781),(2369,798),(2381,811),(2392,822),(2401,834),(2407,848),(2412,866),(2415,885),(2417,908),(2419,932),(2421,962)],n=1500)
farL=smooth([(2272,1590),(2150,1290),(2118,1316)][1:]+[] if 0 else [(2100,1326),(2118,1316),(2136,1304),(2154,1289),(2176,1268),(2196,1244),(2214,1220),(2230,1193),(2250,1163),(2270,1128),(2285,1100),(2296,1070),(2302,1046),(2301,1026),(2292,1006),(2279,985),(2264,957),(2253,934),(2245,914),(2237,900),(2227,888),(2219.5,877),(2218.5,860),(2219,840),(2218,823),(2206,823),(2193,822),(2184,815.5),(2179,808),(2178.5,800)],n=1500)
far=fill(np.r_[farL,farC,[(2440,962),(2440,1000),(2300,1560),(2100,1560)]])
nearC=smooth([(1800,955),(1822,944.5),(1842,937),(1870,927),(1900,914.2),(1930,900.6),(1955,886.5),(1968,883.5),(1987,885.5),(2010,884.7),(2040,883.4),(2066,882.8),(2077,886.5),(2090,901),(2105,922),(2121,945),(2134,963),(2142.5,973),(2143,981),(2138.5,988),(2142,1000),(2150,1019),(2159,1037),(2168,1053),(2170,1061),(2163,1067),(2151,1070.5),(2140,1067.5),(2130,1058),(2121,1044),(2111,1028),(2102,1018)],n=1500)
nearD=smooth([(2102,1018),(2106,1033),(2111,1044.5),(2116.5,1054),(2119,1063),(2118,1070),(2109,1073.5),(2099,1070),(2089,1058),(2077,1045.5),(2061,1032.5),(2046,1024.5),(2025,1020.5),(2004,1016.3),(1984,1020.6),(1960,1029.5),(1930,1042.5),(1900,1054),(1870,1063),(1843,1067),(1820,1066),(1800,1064)],n=1200); near=fill(np.r_[nearC,nearD])
# inside these outlines the picture itself says where skin ends: the wall is grey and dark, skin is warm or bright
def tight(m,band):
    c=G(b,.6); lum=c.mean(2); wl=np.clip((22-(c[...,2]-c[...,0]))/14,0,1)*np.clip((178-lum)/18,0,1); inn=cv2.erode((m>.98).astype('u1'),cv2.getStructuringElement(cv2.MORPH_ELLIPSE,(2*band+1,)*2)).astype('f4'); keep=np.maximum(1-wl,inn); k=(keep>.5).astype('u1')*(m>.02); n,lab=cv2.connectedComponents(k.astype('u1')); big=1+np.argmax(np.bincount(lab.ravel())[1:]); return np.minimum(m,keep)*(cv2.dilate((lab==big).astype('u1'),np.ones((3,3)))>0)
far,near=tight(far,9),tight(near,8); far=np.clip((G(far,1.0)-.48)/.46,0,1); near=np.clip((G(near,.9)-.36)/.5,0,1)
# ---- the second picture's colours become the first one's: only its broad light, not its drawing
def like(m,lin):
    ok=((m>.99)&(cv2.dilate(lin,np.ones((7,7)))==0)).astype('f4'); x0,x1,y0,y1=1700,2460,680,1580; s=(slice(y0,y1),slice(x0,x1)); w=G(ok[s],22); d=G((a[s]-b[s])*ok[s][...,None],22)/np.maximum(w,1e-4)[...,None]; o=b.copy(); o[s]+=np.clip(d,-60,60); return o
# strings of the old picture that lie elsewhere must not leak into its broad light: they are thin, the blur is wide
bf,bn=like(far,FAR),like(near,NEAR)
# ---- the wall anew where the old, wrong hands stood
y0,y1,x0,x1=700,1480,2080,2460; s=(slice(y0,y1),slice(x0,x1)); wall=t.copy(); hole=np.zeros((H,W),'u1'); old=cv2.dilate((fill([(2168,770),(2190,768),(2225,770),(2225,745),(2280,728),(2345,735),(2440,850),(2440,960),(2330,1330),(2100,1340),(2100,1290),(2290,1060),(2300,1020),(2200,890),(2165,830)])>.5).astype('u1'),np.ones((5,5))); poly=np.load('/home/claude/art/poly.npy')*2+.5; room=fill(poly)
ok=((room>.99)&(old==0)&(cv2.dilate((near>.01).astype('u1'),np.ones((9,9)))==0)).astype('f4'); ws=(slice(700,1500),slice(1740,2460)); f=None
for g in (90,45,22): w=G(ok[ws],g); e=G(t[ws]*ok[ws][...,None],g)/np.maximum(w,1e-5)[...,None]; k=np.clip(w/.12,0,1)[...,None]; f=e if f is None else f*(1-k)+e*k
gr=G(rg.normal(size=(H,W)).astype('f4'),1.2)*2.6+G(rg.normal(size=(H,W)).astype('f4'),3)*4; wall[ws]=mix(t[ws],f+gr[ws][...,None],G((old*(room>.5)).astype('f4')[ws],2.5))
# ---- the far hand: on the plain wall, then the strings go, seen at two sizes
z=mix(wall,bf,far*np.clip(room+fill([(2300,1000),(2440,900),(2440,1000),(2400,1100),(2330,1330),(2250,1540),(2200,1420)])*0,0,1)); m=((FAR>0)&(cv2.dilate((far>.02).astype('u1'),np.ones((3,3)))>0)&(room>.3)).astype('u1')*255
np.save('/tmp/far.npy',far); cv2.imwrite('/tmp/in.png',np.clip(z[s],0,255).astype('u1')); cv2.imwrite('/tmp/mask.png',m[s])
o1=lama(np.clip(z[s],0,255).astype('u1'),m[s]).astype('f4'); mm=G((m[s]>0).astype('f4'),.8); z[s]=mix(z[s],o1,np.clip(mm*1.4,0,1)); cv2.imwrite('/tmp/far1.png',np.clip(z[s],0,255).astype('u1'))
np.savez('/tmp/st.npz',z=z,far=far,near=near,bn=bn,wall=wall,room=room,m=m)
