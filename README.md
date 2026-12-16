# 2d Animation Reel

A Codex skill for turning a voiceover into a vertical animated explainer. The agent writes a new scene and camera path for each story. The included Three.js and CPU rendering starter provides the 2D character rig, materials, lighting and export tools. The default export is 1080 × 1920 at 30 fps.

| Ship scale | Waterline | Camera through a cabin window |
| --- | --- | --- |
| ![Ship dwarfing a character](references/98.jpg) | ![Submarine beneath a ship](references/161.jpg) | ![View through a round window](references/881.jpg) |

See [the connected view](references/913.jpg) for a second frame from the window move. These are example frames from one project; every voiceover needs a newly authored scene.

## Install

Clone this repository, or download `continuous-reel.zip` from the repository and extract it. Copy the resulting `continuous-reel` folder as `~/.codex/skills/continuous-reel` and start a fresh Codex chat. The extracted folder must contain `SKILL.md`, `scripts/`, `assets/`, and `references/` together. Attach a narration and try this prompt.

> Use $continuous-reel to animate this voiceover. Show me actual frames and a short camera test before the full render.

For automatic completion, request the finished reel and editable project in the same prompt. Results depend on the scenes the agent authors. Running the starter alone produces a short calibration action.

## Windows, macOS and Linux

Install the skill on Windows under `%USERPROFILE%\.codex\skills\continuous-reel`. On macOS and Linux use `~/.codex/skills/continuous-reel`. Private repositories require access from the owner.

### Docker on all three platforms

Use Docker Desktop with Linux containers or Docker Engine on Linux. From this repository root, create an empty work folder, put voice.mp3 inside it and run these commands in PowerShell or a Unix shell.

```
docker build --platform linux/amd64 -t continuous-reel .
docker run --platform linux/amd64 --rm -it -v "${PWD}/work:/work" continuous-reel
```

Inside the container run the following. The project persists in your work folder. Give your coding agent access to that project. Use the same container for previews and rendering. The amd64 image can run slower under emulation on ARM.

```sh
SKILL=/opt/continuous-reel
python3 "$SKILL/scripts/reel.py" prepare /work/project /work/voice.mp3
cd /work/project
npm install
```

### Native build

Tested on Apple Silicon with Node 22, npm, Python 3, NumPy, OpenCV, Apple command line tools, FFmpeg with libx264, ffprobe and Embree 4 from Blender for macOS. Blender stays closed. Linux requires clang++, pthreads and Embree 4 development libraries. On Windows use the x64 Visual Studio developer shell with LLVM clang++, set EMBREE_ROOT to the Embree 4 SDK directory containing lib/embree4.lib, and put its bin directory on PATH. Use python instead of python3 on Windows and pass absolute paths to the Python scripts. Native macOS was tested locally. Linux, Docker and Windows builds are unverified. Optional word timing uses faster-whisper with a locally cached base model. No API key is required by the render scripts.

Set SKILL, PROJECT and AUDIO to absolute paths. Use a fresh project directory. Run the following in a shell.

```sh
SKILL="$HOME/.codex/skills/continuous-reel"
PROJECT="$HOME/Movies/my-reel"
AUDIO="$HOME/Downloads/voice.mp3"
python3 "$SKILL/scripts/reel.py" prepare "$PROJECT" "$AUDIO"
cd "$PROJECT"
npm install
# Optional with a cached speech model
python3 "$SKILL/scripts/timing.py" .
```

After the agent authors the scene and mix, use preview times within the recording.

```sh
python3 reel.py preview . 0 1 2 --draft
python3 reel.py motion . 0 2
python3 reel.py render .
python3 reel.py verify .
```

For a revision of an existing 1080 × 1920, 30 fps export, edit the scene and run the following with inclusive frame ranges. Keep the original duration. This rerenders selected frames, re-encodes the video and copies the original audio into revision.mp4. Archive an earlier revision before repeating.

```sh
python3 "$SKILL/scripts/patch.py" . reel.mp4 88-110 150-175
```

## Assets

The four stills illustrate the Zebra Ship Rev 4 visual style. The starter includes CC0 surface maps from [Poly Haven](https://polyhaven.com/license) for brick, concrete, metal plate, blue metal, denim, plywood and rough wood. See [third-party notices](THIRD_PARTY_NOTICES.md) for provenance. Keep private recordings and generated project files outside this repository.

## License

Original code and instructions are [MIT licensed](LICENSE), including commercial use. Bundled Poly Haven textures are CC0. Installed dependencies retain their own licenses.
