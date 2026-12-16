"""Build from the project root with a Clang C++20 driver and Embree 4."""
import os, sys, shutil, subprocess
from pathlib import Path
compiler=shutil.which('clang++')
if not compiler:
    raise SystemExit('Install LLVM clang++ or use the Docker build in README.md')
root=Path(os.getenv('EMBREE_ROOT','/Applications/Blender.app/Contents/Resources' if sys.platform=='darwin' else '/usr'))
lib=root/'lib'
flags=['-std=c++20','-O3','-ffast-math','studio/studio.cpp']
if os.name=='nt':
    flags += [str(lib/'embree4.lib'),'-o','studio/studio.exe']
else:
    flags += ['-pthread','-L'+str(lib),'-Wl,-rpath,'+str(lib),'-lembree4','-o','studio/studio']
subprocess.run([compiler,*flags],check=True)
