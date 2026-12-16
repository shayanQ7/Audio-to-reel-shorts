"""Time a local voiceover with a cached speech recognition model."""
import sys,json
from pathlib import Path
from faster_whisper import WhisperModel
p=Path(sys.argv[1])
model=WhisperModel(sys.argv[2] if len(sys.argv)>2 else 'base',device='cpu',compute_type='int8',cpu_threads=2,local_files_only=True)
segments,info=model.transcribe(str(p/'track.m4a'),word_timestamps=True,beam_size=3)
data=[dict(start=s.start,end=s.end,text=s.text,words=[[w.start,w.end,w.word,round(w.probability,3)] for w in s.words]) for s in segments]
if not data: raise SystemExit('No speech recognized')
(p/'timing.json').write_text(json.dumps(data,ensure_ascii=False,indent=2))
print(info.language,len(data),data[-1]['end'])
