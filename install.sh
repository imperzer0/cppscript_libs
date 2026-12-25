#!/bin/bash

set -eu

SOURCEDIR="$(dirname "$0")"

cd "$SOURCEDIR"

if [[ ! -d "${SOURCEDIR}/cmake-build-release/" ]]; then
  echo "${SOURCEDIR}/cmake-build-release/ does not exist." >&2
  exit 1
fi

sudo cp -fv "${SOURCEDIR}"/cmake-build-release/lib*.so /usr/local/lib/ || exit 2;

for dir in "${SOURCEDIR}"/include/*; do
  dir="$(basename "$dir")"
  sudo rm -rfv "/usr/local/include/$dir"
done
sudo cp -rfv "${SOURCEDIR}"/include/* "/usr/local/include/" || exit 3;

