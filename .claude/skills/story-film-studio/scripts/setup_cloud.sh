#!/bin/sh
# Prepares a cloud session (Ubuntu or Debian, no graphics card) for stills. Run it once per session.
S=; [ "$(id -u)" = 0 ] || S=sudo
$S apt-get update -qq && $S apt-get install -y -qq --no-install-recommends clang libegl-dev libopengl-dev zlib1g-dev libegl1 libgl1-mesa-dri ffmpeg
export EGL_PLATFORM=surfaceless LIBGL_ALWAYS_SOFTWARE=1
python3 "$(dirname "$0")/short.py" check
