"""Replace selected frame intervals in an existing 30 fps project."""
from pathlib import Path
import subprocess as sp,os,sys,json,cv2
src=Path(sys.argv[2]).resolve()
os.chdir(sys.argv[1])
n=json.loads(Path('reel.json').read_text())['frames']
ids=set()
for item in sys.argv[3:]:
 a,b=map(int,item.split('-'))
 if not 0<=a<=b<n:raise ValueError(item)
 ids.update(range(a,b+1))
if not ids or not src.exists() or Path('revision.mp4').exists():raise SystemExit('Check source, ranges and existing revision.mp4')
cv2.setNumThreads(1)
sp.run([sys.executable,'materials.py'],check=True)
sp.run([sys.executable,'studio/build.py'],check=True)
for k in range(0,len(ids),180):
 batch=list(map(str,sorted(ids)[k:k+180]))
 sp.run(['node','studio/export.mjs',*batch],check=True)
 sp.run([('studio/studio.exe' if os.name=='nt' else 'studio/studio'),'1080',*batch],check=True)
decode=sp.Popen(['ffmpeg','-v','error','-threads','1','-i',src,'-an','-pix_fmt','yuv420p','-f','rawvideo','-'],stdout=sp.PIPE)
encode=sp.Popen(['ffmpeg','-y','-v','error','-f','rawvideo','-pix_fmt','yuv420p','-s','1080x1920','-r','30','-i','-','-i',src,'-map','0:v','-map','1:a','-c:v','libx264','-threads','2','-crf','13','-preset','veryfast','-c:a','copy','-movflags','+faststart','revision.mp4'],stdin=sp.PIPE)
for i in range(n):
 data=decode.stdout.read(3110400)
 assert len(data)==3110400
 if i in ids:
  a=cv2.imread('studio/test%d.ppm'%i)
  assert a.shape==(1920,1080,3),i
  data=cv2.cvtColor(a,cv2.COLOR_BGR2YUV_I420)
 encode.stdin.write(data)
 if i%300==0:print(i,flush=True)
encode.stdin.close()
assert decode.wait()==encode.wait()==0
