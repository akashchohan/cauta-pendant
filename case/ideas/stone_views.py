"""Draws river-stone.jpg, the fitted stone of ../stone.py, from three sides. In this folder: swiftc -O -o render render.swift; python3 stone_views.py 800 48"""
import subprocess,sys,numpy as np
from PIL import Image,ImageDraw,ImageFont
B=str(__import__("pathlib").Path(__file__).parents[2]/"build/screens")+"/"
#        kind yaw  pitch cy span gy gz
W=[("Worn","",[0,-.30,.04,.6,12.6,0,1.17],"01-home"),("From the side","",[0,-1.02,.06,.6,12.6,0,1.17],"30-speaks"),("From behind","",[0,2.72,.04,.6,12.6,0,1.17],"01-home")]
side,passes=int(sys.argv[1]),sys.argv[2]
np.array([w[2] for w in W],np.float32).tofile("in"); np.concatenate([np.array(Image.open(B+w[3]+".ppm").convert("RGBA")).ravel() for w in W]).tofile("screens")
r=subprocess.run(["./render","in","out",str(side),passes,"stone.metal","7","screens"],capture_output=True,text=True)
if r.returncode: sys.exit((r.stdout+r.stderr)[:3000])
a=np.fromfile("out",np.uint8).reshape(-1,side,side,4)[...,:3]
Image.fromarray(np.concatenate(list(a),1)).save("river-stone.jpg",quality=92)
