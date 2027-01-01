import sys,glob,os
from PIL import Image
n,g=sys.argv[1],sys.argv[2]; b=[float(v) for v in sys.argv[3:7]]
r=max(glob.glob("../testenv-runs/*"),key=os.path.getmtime)+"/shots/"; im=Image.open(r+n+"-"+g+".png").convert("RGB"); w,h=im.size
im=im.crop((int(b[0]*w),int(b[1]*h),int(b[2]*w),int(b[3]*h))); s=min(1100/im.width,700/im.height); im=im.resize((int(im.width*s),int(im.height*s)))
im.point(lambda v:min(255,int((v/255)**.7*255))).save("look.png")
