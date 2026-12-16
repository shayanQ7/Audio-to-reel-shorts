import cv2 as cv,numpy as np
names=['red_brick_03','concrete_floor_worn_02','metal_plate','denim_fabric','plywood','rough_wood','blue_metal_plate']
thumbs=[]
with open('surfaces.bin','wb') as out:
 for n in names:
  for kind in ['Diffuse','nor_gl']:
   a=cv.imread('assets/'+n+kind+'.jpg')
   if kind=='Diffuse':thumbs.append(cv.resize(a,(106,106)))
   out.write(cv.resize(a,(1024,1024))[:,:,::-1].tobytes())
