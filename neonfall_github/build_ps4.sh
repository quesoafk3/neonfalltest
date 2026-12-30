#!/usr/bin/env bash
set -e
cd "$(dirname "$0")"
# Carpeta data/ (metadatos del PKG) tomada del ejemplo oficial de PacBrew
if [ ! -d data ]; then
  git clone --depth 1 https://github.com/PacBrew/ps4-openorbis-sample.git .sample
  cp -r .sample/data ./data
  rm -rf .sample
fi
source /opt/pacbrew/ps4/openorbis/ps4vars.sh
mkdir -p build-ps4 && cd build-ps4
openorbis-cmake -G "Unix Makefiles" ..
make neonfall_pkg
find . -name '*.pkg'
