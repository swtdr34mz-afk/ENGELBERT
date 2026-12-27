import zipfile,pickle,numpy as np,onnx,onnxruntime as ort,cv2,sys,time
from onnx import helper as h,numpy_helper as nh,TensorProto as T
# the weights read without torch and without running anything in them
def weights(p):
    z=zipfile.ZipFile(p); root=[n for n in z.namelist() if n.endswith('data.pkl')][0][:-8]
    class S(dict): pass
    def rebuild(st,off,size,stride,*a): return st[off:off+int(np.prod(size))].reshape(size)
    class U(pickle.Unpickler):
        def find_class(s,m,n):
            if n=='_rebuild_tensor_v2': return rebuild
            if n in('FloatStorage','HalfStorage'): return 'f4' if n[0]=='F' else 'f2'
            if (m,n)==('collections','OrderedDict'): return S
            raise pickle.UnpicklingError(m+n)
        def persistent_load(s,p): return np.frombuffer(z.read(root+'data/'+p[2]),p[1]).astype('f4')
    d=U(z.open(root+'data.pkl')).load(); return d.get('params_ema',d.get('params',d))
def graph(w):
    N,I=[],[]; c=[0]
    def new(): c[0]+=1; return f't{c[0]}'
    def op(t,i,**k): o=new(); N.append(h.make_node(t,i,[o],**k)); return o
    def conv(x,n):
        for s in('weight','bias'): I.append(nh.from_array(w[f'{n}.{s}'],f'{n}.{s}'))
        return op('Conv',[x,f'{n}.weight',f'{n}.bias'],kernel_shape=[3,3],pads=[1]*4)
    I.append(nh.from_array(np.float32(.2),'k')); I.append(nh.from_array(np.float32([1,1,2,2]),'s2')); L=lambda x:op('LeakyRelu',[x],alpha=.2)
    x='x'; 
    if w['conv_first.weight'].shape[1]==12: x=op('SpaceToDepth',[x],blocksize=2)
    f=conv(x,'conv_first'); b=f
    # pixel_unshuffle and SpaceToDepth order the channels differently
    for i in range(23):
        r=b
        for d in(1,2,3):
            p=f'body.{i}.rdb{d}.conv'; q=[b]
            for j in range(1,5): q.append(L(conv(op('Concat',q,axis=1) if len(q)>1 else q[0],p+str(j))))
            b=op('Add',[b,op('Mul',[conv(op('Concat',q,axis=1),p+'5'),'k'])])
        b=op('Add',[r,op('Mul',[b,'k'])])
    f=op('Add',[f,conv(b,'conv_body')])
    for n in('conv_up1','conv_up2'): f=L(conv(op('Resize',[f,'','s2'],mode='nearest',coordinate_transformation_mode='asymmetric',nearest_mode='floor'),n))
    y=conv(L(conv(f,'conv_hr')),'conv_last'); N.append(h.make_node('Identity',[y],['y']))
    g=h.make_graph(N,'g',[h.make_tensor_value_info('x',T.FLOAT,[1,3,None,None])],[h.make_tensor_value_info('y',T.FLOAT,None)],I); return h.make_model(g,opset_imports=[h.make_opsetid('',17)],ir_version=9)
w=weights(sys.argv[1])
if w['conv_first.weight'].shape[1]==12: a=w['conv_first.weight']; w['conv_first.weight']=np.concatenate([a[:,[c*4+k for c in range(3)]] for k in range(4)],1)
s=ort.InferenceSession(graph(w).SerializeToString(),providers=['CPUExecutionProvider'])
im=cv2.imread(sys.argv[2]); 
if len(sys.argv)>4: x,y,W,H=map(int,sys.argv[4].split(',')); im=im[y:y+H,x:x+W]
H,W=im.shape[:2]; sc=2 if 'x2' in sys.argv[1] else 4; out=np.zeros((H*sc,W*sc,3),'u1'); P=24; B=320; t=time.time()
for y in range(0,H,B):
    for x in range(0,W,B):
        y0,x0=max(0,y-P),max(0,x-P); q=im[y0:min(H,y+B+P),x0:min(W,x+B+P)]; h_,w_=q.shape[:2]; q=np.pad(q,((0,h_%2),(0,w_%2),(0,0)),'edge')
        r=s.run(None,{'x':(q[...,::-1].astype('f4')/255).transpose(2,0,1)[None]})[0][0].transpose(1,2,0)[...,::-1]; h1,w1=min(B,H-y)*sc,min(B,W-x)*sc; a,b=(y-y0)*sc,(x-x0)*sc
        out[y*sc:y*sc+h1,x*sc:x*sc+w1]=np.clip(r[a:a+h1,b:b+w1]*255+.5,0,255)
    print(y,round(time.time()-t),flush=True)
cv2.imwrite(sys.argv[3],out)
