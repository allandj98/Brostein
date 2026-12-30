"""Signed distances to the actual winding Calp shoreline. Preserve the coves on both sides of Penyal d'Ifac."""
from pathlib import Path
import numpy as np,cv2,json,sys
base=Path(sys.argv[1]); seg=[]
for line in open(base/'osm.jsonl',encoding='utf8'):
 if 'coastline' not in line:continue
 k,t,p,n=json.loads(line)
 if t.get('natural')=='coastline':
  seg.append((np.array(p)[:,::-1]-[38.695,.015])*[111010.,86994.])
cv2.setNumThreads(2)
field=np.zeros((8100,10800),np.uint8)
def grid(p):return np.rint((p+[16200,21600])/4)[:,::-1].astype('int32').copy()
cv2.polylines(field,[grid(p) for p in seg],False,1,1)
cv2.floodFill(field,None,(10400,100),2)
def query(lon,lat):
 y,x=grid((np.array([[lat,lon]])-[38.695,.015])*[111010.,86994.])[0]
 print(lon,lat,field[x,y])
 return field[x,y]
print(len(seg))
assert query(.05,38.645)==0 and query(.1,38.61)==2 and query(-.06,38.72)==0
dst=cv2.distanceTransform(np.uint8(field!=1),cv2.DIST_L2,3,dstType=cv2.CV_32F)
dst[field==2]*=-1
np.save(base/'coast',np.rint(dst.clip(-3200,3200)*10).astype(np.int16))
print('ready')
