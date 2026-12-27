import cv2,numpy as np
from scipy import ndimage as nd
im=cv2.imread('/mnt/user-data/uploads/5ed85e40-image.png').astype('f4'); H,W=im.shape[:2]; poly=np.load('poly.npy'); q=lambda pts:np.array([[840+a/1.8,100+b/1.8] for a,b in pts])
def fill(p,ss=8): m=np.zeros((H*4,W*4),'u1'); cv2.fillPoly(m,[np.round((np.asarray(p)*4+1.5)*16).astype('i4')],255,shift=4); return cv2.resize(m,(W,H),interpolation=cv2.INTER_AREA).astype('f4')/255
room=fill(poly)
left=fill(q([(-40,715),(0,703),(60,680),(130,655),(205,631),(250,617),(300,614),(354,614),(382,643),(402,673),(417,700),(422,722),(443,768),(441,782),(426,783),(406,756),(399,764),(399,784),(382,783),(350,756),(320,745),(290,744),(230,747),(170,772),(100,792),(0,824),(-40,834)]))
left=np.clip(nd.distance_transform_edt(left>.5)-2.1,0,1).astype('f4'); left=cv2.GaussianBlur(left,(0,0),.6)
right=fill(q([(448,530),(461,520),(500,518),(514,496),(545,485),(584,488),(614,528),(642,566),(657,598),(663,650),(668,700),(700,740),(620,1000),(500,1200),(395,1010),(403,984),(440,950),(470,918),(510,858),(545,813),(564,770),(567,736),(549,702),(529,667),(513,627),(495,592),(485,562),(462,560),(452,546)]))
hands=np.maximum(left,right); wall=room*(1-hands)
# the wall behind: what most of it is around each place, without anything thin and upright; its own fine grain comes back
sure=(nd.binary_erosion(room>.99,iterations=3))&(nd.binary_dilation(hands>.01,iterations=3)==0); g=im.mean(2); lap=np.abs(g-cv2.GaussianBlur(g,(0,0),5)); w=(sure&(nd.uniform_filter(lap,(9,3))<3.2)).astype('f4')
def spread(s): return cv2.GaussianBlur(w,(0,0),s),cv2.GaussianBlur(im*w[...,None],(0,0),s)
out=None
for s in (90,45,24,13): a,b=spread(s); e=b/np.maximum(a,1e-6)[...,None]; k=np.clip(a/.10,0,1)[...,None]; out=e if out is None else out*(1-k)+e*k
rg=np.random.default_rng(3); gr=cv2.GaussianBlur(rg.normal(size=(H,W)),(0,0),1.1)*3.2+cv2.GaussianBlur(rg.normal(size=(H,W)),(0,0),9)*26; W_=out+gr[...,None]
# strings across the hand, the arm, the soundboard and under the neck: each one traced, every row closed from both sides
arm=im.copy(); poly_=poly; n_=np.load('poly.npy')[:13]
OLD=[895.6,909.4,926,944.4,963.3,978.9,993.5,1003.5,1022,1041,1061,1080,1097,1116,1134.4,1151,1165.5]
TR=[([(1119,376),(1119,394)],6),([(1141,358),(1139,392),(1135,424)],9),([(1131.5,414),(1131,440),(1130,478)],7),([(1163,340),(1163.5,400),(1163,440),(1161.5,500),(1159.5,530),(1158,610),(1156,668)],9),([(1197,350),(1194,408),(1189,450),(1185,480),(1181.5,512),(1180,548)],10),([(1175.5,518),(1173.5,560),(1172,616)],6),([(1144.5,440),(1144,505)],7),([(1111,408),(1108.5,450)],5),
 ([(1136.5,556),(1136.5,590)],7,-1.2),([(1136.5,590),(1136,690)],7),([(1120.5,590),(1121,630),(1122.5,672)],5),([(1125.5,664),(1124.5,750)],5),([(1115,583),(1114,612)],9,-1.15),([(1114,612),(1112.5,700),(1111,736)],9),([(1111,736),(1110.5,750),(1110,778)],9,1.41),([(1093,612),(1091.5,645)],10,-.9),([(1091.5,645),(1090.5,702)],10),([(1090.5,702),(1088,740),(1087,790)],10,1.41),([(1106,604),(1101,662)],6),([(1073,640),(1072.5,680)],8,-.4),([(1072.5,680),(1072.5,690),(1069,722),(1066,745),(1066.5,764)],8,1.41),([(1141.5,545),(1142,700)],6)]
for x in OLD: y=float(np.interp(x,n_[:,0],n_[:,1])); TR.append(([(x-.5,y-34),(x,y+3)],7,float(np.interp(x+8,n_[:,0],n_[:,1])-np.interp(x-8,n_[:,0],n_[:,1]))/16))
for x,y0,y1 in ((961,533,556),(977,555,584),(990,574,622),(1003,593,650),(1011,612,662),(1027,628,668),(1043,646,700),(1055,664,745)): TR.append(([(x,y0),(x-1,y1)],6,1.41))
def close(z,P,w,k=0.):
    P=np.array(P,float)
    for y in range(int(P[0,1]),int(P[-1,1])+1):
        c=np.interp(y,P[:,1],P[:,0]); i0,i1=int(np.floor(c-w/2)),int(np.ceil(c+w/2)); n=i1-i0
        for x in range(i0+1,i1): t=(x-i0)/n; f=lambda xx:sum(sam(xx+d,y+k*(xx+d-x)) for d in (-1,0,1))/3; new.append((y,x,f(i0-1)*(1-t)+f(i1+1)*t))
def sam(x,y): j=int(np.floor(y)); f=y-j; return arm[j,int(x)]*(1-f)+arm[j+1,int(x)]*f
for q_ in TR:
    new=[]; close(arm,*q_)
    for y,x,v_ in new: arm[y,x]=v_
soft=cv2.GaussianBlur(arm,(0,0),.8); ch=(np.abs(arm-im).max(2)>.5).astype('f4'); ch=cv2.GaussianBlur(ch,(0,0),.8)[...,None]; arm=arm*(1-ch)+soft*ch+ch*rg.normal(size=(H,W,1))*1.6
z=arm*(1-wall[...,None])+W_*wall[...,None]
np.save('clean.npy',z.astype('f4')); np.save('left.npy',left)
c=lambda a:cv2.resize(a[100:800,840:1260],None,fx=1.8,fy=1.8,interpolation=cv2.INTER_CUBIC); cv2.imwrite('c1.png',np.clip(c(z),0,255).astype('u1'))
