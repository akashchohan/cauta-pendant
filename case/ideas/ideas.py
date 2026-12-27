"""Draws pendant-ideas.jpg: six other shapes at true size. In this folder: swiftc -O -o render render.swift; python3 ideas.py 640 40"""
import subprocess,sys,numpy as np
from PIL import Image,ImageDraw,ImageFont
B=str(__import__("pathlib").Path(__file__).parents[2]/"build/screens")+"/"  # test.sh draws these screens
#        kind yaw  pitch cy span gy gz
W=[("River stone","7 x 8 x 2.5 cm · smooth dark stone, leather cord",[0,-.34,.05,1.2,13.6,-.35,1.06],"01-home"),
   ("Capsule","5.4 x 9 x 2 cm · the slimmest, battery below the screen",[1,-.38,.05,.9,15.0,1.35,1.04],"30-speaks"),
   ("Coin","6.3 x 6.3 x 2.5 cm · brass and woven cloth, smaller speaker",[2,-.36,.05,1.2,12.6,0,1.30],"29-chill"),
   ("Little Cauta","6.3 x 9 x 3 cm · its body is the case, the screen its head",[3,-.30,.05,.2,14.6,.85,1.17],"../old/01-home"),
   ("Drop","6 x 8.6 x 2.5 cm · clear green, glows softly from inside",[4,-.36,.05,1.0,14.4,-.75,1.30],"29-romantic"),
   ("Soft pouch","6.1 x 7.1 x 2.5 cm · knitted cover, warm to touch, washable",[5,-.34,.05,1.2,13.6,-.1,1.27],"29-wise")]
side,passes=int(sys.argv[1]),sys.argv[2]
np.array([w[2] for w in W],np.float32).tofile("in"); np.concatenate([np.array(Image.open(B+w[3]+".ppm").convert("RGBA")).ravel() for w in W]).tofile("screens")
r=subprocess.run(["./render","in","out",str(side),passes,"ideas.metal","7","screens"],capture_output=True,text=True)
if r.returncode: sys.exit((r.stdout+r.stderr)[:3000])
a=np.fromfile("out",np.uint8).reshape(-1,side,side,4)[...,:3]
g,foot=side//40,side//7; sheet=Image.new("RGB",(side*3+g*4,(side+foot)*2+g*2),(244,241,236)); d=ImageDraw.Draw(sheet); f=lambda s,i=0: ImageFont.truetype("/System/Library/Fonts/HelveticaNeue.ttc",s,index=i)
for i,w in enumerate(W):
    x,y=g+(i%3)*(side+g),g+(i//3)*(side+foot); sheet.paste(Image.fromarray(a[i]),(x,y)); d.text((x+side/2,y+side+foot*.32),f"{i+1}  {w[0]}",(38,36,33),f(side//19,10),"mm"); d.text((x+side/2,y+side+foot*.70),w[1],(120,113,104),f(side//32),"mm")
sheet.save("ideas.jpg",quality=92)
