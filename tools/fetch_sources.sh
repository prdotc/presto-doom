#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
fetch() {
    name=$1
    url=$2
    revision=$3
    dest=build/$name
    if [ ! -e "$dest" ]; then
        git init -q "$dest"
        git -C "$dest" remote add origin "$url"
    fi
    if [ "$(git -C "$dest" remote get-url origin)" != "$url" ]; then
        echo "Unexpected repository at $dest" >&2
        exit 1
    fi
    if ! git -C "$dest" rev-parse --verify HEAD >/dev/null 2>&1; then
        git -C "$dest" fetch --depth 1 origin "$revision"
        git -C "$dest" checkout -q --detach FETCH_HEAD
    fi
    test "$(git -C "$dest" rev-parse HEAD)" = "$revision"
    test -z "$(git -C "$dest" status --porcelain --untracked-files=no)"
}
fetch pico-sdk https://github.com/raspberrypi/pico-sdk.git bddd20f928ce76142793bef434d4f75f4af6e433
fetch picotool https://github.com/raspberrypi/picotool.git de8ae5ac334e1126993f72a5c67949712fd1e1a4
fetch presto https://github.com/pimoroni/presto.git b96a8cbe3ff0b22213141e3d3810e8217a288b89
fetch pimoroni-pico https://github.com/pimoroni/pimoroni-pico.git 6bcec5a05e2e65e065b791b60be31f56afd15a03
fetch rp2040-doom https://github.com/kilograham/rp2040-doom.git 29a453c980918a03e40fc8b69b024e7a3bdb5dc2
fetch pico-extras https://github.com/raspberrypi/pico-extras.git f05d4f7371802440cadd36744789a26944d950ac
