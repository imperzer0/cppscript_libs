#!/bin/bash

set -eu

SOURCEDIR="$(dirname "$0")"

cd "$SOURCEDIR"

cmake -B cmake-build -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTS=ON
cmake --build cmake-build --config Release -j
ctest --test-dir cmake-build -C Release --output-on-failure

if [[ ! -d "${SOURCEDIR}/cmake-build/" ]]; then
  echo "${SOURCEDIR}/cmake-build/ does not exist." >&2
  exit 1
fi

sudo cp -fv "${SOURCEDIR}"/cmake-build/lib*.so /usr/local/lib/ || exit 2;

for dir in "${SOURCEDIR}"/include/*; do
  dir="$(basename "$dir")"
  sudo rm -rfv "/usr/local/include/$dir"
done
sudo cp -rfv "${SOURCEDIR}"/include/* "/usr/local/include/" || exit 3;

