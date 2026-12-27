import cv2,numpy as np
im=cv2.imread('/mnt/user-data/uploads/5ed85e40-image.png').astype('f4'); H,W=im.shape[:2]
# the room of the strings: under the neck, above the soundboard, left of the pillar
P=lambda pts:np.array([[860+a/3,120+b/3] for a,b in pts])
neck=P([(20,790),(110,806),(200,800),(300,770),(400,700),(470,630),(545,545),(610,455),(680,335),(750,235),(815,165),(870,130),(945,108)])      # its lower edge
board=P([(10,812),(110,945),(180,1050),(300,1215),(420,1370),(560,1560),(680,1735),(790,1915)])      # the edge of the soundboard against the wall
pil=P([(945,108),(985,205),(1050,250),(1070,330),(1100,480),(1118,600),(1100,900),(1050,1090),(1010,1290),(900,1590),(790,1915)])
poly=np.r_[neck,pil[1:],board[::-1][1:]]; room=np.zeros((H,W),'u1'); cv2.fillPoly(room,[np.round(poly*16).astype('i4')],255,shift=4); np.save('poly.npy',poly)
np.save('poly.npy', poly)
