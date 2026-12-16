"""Prepare the audio, preview authored scenes, render and check a vertical reel."""
import sys, argparse, json, math, os, shutil, subprocess as sp
from pathlib import Path

def run(*args, **kwargs):
    return sp.run(args, check=True, **kwargs)

def probe(file):
    return json.loads(sp.check_output(['ffprobe','-v','error','-show_streams','-of','json',file]))['streams']

def media(file, kind):
    return next(s for s in probe(file) if s['codec_type']==kind)

def prepare(a):
    assets=Path(__file__).resolve().parent.parent/'assets'
    if a.project.exists():
        raise SystemExit('Choose a new project directory to preserve existing edits.')
    if not a.audio.is_file() or a.start<0 or (a.duration is not None and a.duration<=0):
        raise SystemExit('Supply a readable file, nonnegative start and positive optional duration.')
    media(a.audio,'audio')
    shutil.copytree(assets/'starter',a.project)
    shutil.copy2(__file__,a.project/'reel.py')
    track=a.project/'track.m4a'
    length=[] if a.duration is None else ['-t',str(a.duration)]
    run('ffmpeg','-v','error','-i',a.audio,'-ss',str(a.start),*length,'-map','0:a:0','-vn','-ar','48000','-c:a','aac','-b:a','224k',track)
    seconds=float(media(track,'audio')['duration'])
    if seconds<=0 or (a.duration and seconds<a.duration-.035):
        raise SystemExit('The requested interval exceeds the available audio. Check the source duration.')
    cfg=dict(seconds=seconds,frames=math.ceil(seconds*30-1e-6),fps=30,start=a.start)
    (a.project/'reel.json').write_text(json.dumps(cfg,indent=2))
    print(cfg)

def build():
    run(sys.executable,"materials.py")
    run('node','studio/export.mjs')
    run(sys.executable,'studio/build.py')

def main():
    p=argparse.ArgumentParser()
    sub=p.add_subparsers(dest='action',required=True)
    for verb in ('prepare','preview','motion','render','verify'):
        q=sub.add_parser(verb)
        q.add_argument('project',type=Path)
        if verb=='prepare':
            q.add_argument('audio',type=Path)
            q.add_argument('--start',type=float,default=0)
            q.add_argument('--duration',type=float)
        if verb=='motion':
            q.add_argument('start',type=float)
            q.add_argument('duration',type=float)
        if verb=='preview':
            q.add_argument('--draft',action='store_true')
            q.add_argument('times',nargs='*',type=float)
    a=p.parse_args()
    if a.action=='prepare':
        return prepare(a)
    os.chdir(a.project)
    cfg=json.loads(Path('reel.json').read_text())
    n=cfg['frames']
    if a.action=='preview':
        frames=sorted({max(0,min(n-1,round(t*30))) for t in a.times} or {i*(n-1)//8 for i in range(9)})
        build()
        run(('studio/studio.exe' if os.name=='nt' else 'studio/studio'),'360' if a.draft else '1080',*map(str,frames))
        for i in frames:
            run('ffmpeg','-v','error','-y','-i',f'studio/test{i}.ppm','-frames:v','1',f'studio/frame{i}.png')
        print('Preview frames',frames)
        return
    if a.action=='motion':
        i=round(a.start*30)
        j=min(n,i+round(a.duration*30))
        if i<0 or j<=i: raise SystemExit('Invalid motion interval')
        build()
        with sp.Popen([('studio/studio.exe' if os.name=='nt' else 'studio/studio'),'540','v',str(i),str(j)],stdout=sp.PIPE) as proc:
            try:
                run('ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-video_size','540x960','-framerate','30','-i','-','-ss',str(i/30),'-i','track.m4a','-t',str((j-i)/30),'-threads','1','-filter_threads','1','-c:v','libx264','-crf','15','-pix_fmt','yuv420p','-c:a','aac','studio/motion.mp4',stdin=proc.stdout)
            finally: proc.stdout.close()
            if proc.wait() or int(media('studio/motion.mp4','video')['nb_frames'])!=j-i: raise SystemExit('Incomplete motion test')
        return
    out=Path('reel.mp4')
    temp=Path('rendering.mp4')
    if a.action=='render':
        if out.exists():
            raise SystemExit('Archive reel.mp4 before making another revision.')
        build()
        with open('studio/progress.log','w') as log, sp.Popen(
            [('studio/studio.exe' if os.name=='nt' else 'studio/studio'),'1080','v','0',str(n)],stdout=sp.PIPE,stderr=log) as renderer:
            try:
                run('ffmpeg','-v','error','-y','-f','rawvideo','-pix_fmt','rgb24','-video_size','1080x1920',
                    '-framerate','30','-i','-','-i','track.m4a','-map','0:v','-map','1:a','-filter_threads','1',
                    '-threads','1','-c:v','libx264','-preset','veryfast','-crf','15','-pix_fmt','yuv420p',
                    '-c:a','copy','-movflags','+faststart',temp,stdin=renderer.stdout)
            finally:
                renderer.stdout.close()
            if renderer.wait()!=0:
                raise SystemExit('Renderer failed. Inspect studio/progress.log.')
    file=temp if a.action=='render' else out
    v=media(file,'video')
    audio=media(file,'audio')
    if (v['width'],v['height'],int(v['nb_frames']),v['r_frame_rate'])!=(1080,1920,n,'30/1') or abs(float(audio['duration'])-cfg['seconds'])>.035 or abs(float(v['duration'])-float(audio['duration']))>.035:
        raise SystemExit('Unexpected video size, frame count or audio sync.')
    result=run('ffmpeg','-nostats','-xerror','-threads','2','-i',file,'-filter_threads','1','-vf',
        'scale=180:320,blackdetect=d=0','-f','null','-',stderr=sp.PIPE,text=True)
    for line in result.stderr.splitlines():
        if 'black_start:' in line: raise SystemExit('Inspect dark interval before delivery '+line)
    if a.action=='render':
        temp.rename(out)
    print(out.resolve(),n,'frames',audio['duration'],'seconds of audio')

if __name__=='__main__':
    main()
