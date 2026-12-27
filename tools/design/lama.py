import torch,cv2,sys,numpy as np
m=torch.jit.load('/home/claude/up/big-lama.pt',map_location='cpu').eval()
def lama(im,mask): # BGR u1, mask u1
    h,w=im.shape[:2]; H,W=(h+7)//8*8,(w+7)//8*8; p=((0,H-h),(0,W-w)); a=np.pad(im,p+((0,0),),'reflect')[...,::-1].copy(); k=np.pad(mask,p,'reflect')
    with torch.no_grad(): o=m(torch.from_numpy(a.transpose(2,0,1)[None].astype('f4')/255),torch.from_numpy((k>0).astype('f4')[None,None]))
    return np.clip(o[0].permute(1,2,0).numpy()[:h,:w,::-1]*255+.5,0,255).astype('u1')
