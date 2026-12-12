#!/usr/bin/env bash
# Run from the checkout root by the Visual Studio Makefile projects.
set -eu
program=$1
config=$2
action=$3

out="build/vs/$config/$program"
target=homm2

if [[ $action == clean ]]; then
    if [[ -f $out/build.ninja ]]; then cmake --build "$out" --target clean; fi
    exit 0
fi

# Use the Windows package's compiler, dependency paths and cross flags.
read -ra flags <<< "$cmakeFlags"
cmake -S . -B "$out" -G Ninja "${flags[@]}" -DBUILD_TESTING=OFF \
    -DCMAKE_BUILD_TYPE="${config%%-*}"
if [[ $action == rebuild ]]; then cmake --build "$out" --target clean; fi
cmake --build "$out" --target "$target"
