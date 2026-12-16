FROM node:22-trixie-slim
RUN apt-get update && apt-get install -y --no-install-recommends clang libembree-dev python3 python3-numpy python3-opencv ffmpeg && rm -rf /var/lib/apt/lists/*
COPY . /opt/continuous-reel
WORKDIR /work
CMD ["bash"]
