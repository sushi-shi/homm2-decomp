#!/usr/bin/env bash
# Run from the checkout root by the Visual Studio Makefile projects.
set -eu
program=$1
config=$2
action=$3

# Both programs share the localization step, import libraries and Ninja log.
mkdir -p build
exec 9>"build/$config.lock"
flock 9
graph=build.ninja
if [[ $config == en ]]; then graph=build-en.ninja; fi
if [[ $action != build ]]; then
    ninja -f "$graph" -t clean "$program"
    if [[ $action == clean ]]; then exit 0; fi
fi
python3 build.py "--$config" --target "$program"
