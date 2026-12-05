#!/bin/sh
set -eu

ARCH=$(uname -m)                      
VER=3.19.1
FILE=alpine-minirootfs-$VER-$ARCH.tar.gz
URL=https://dl-cdn.alpinelinux.org/alpine/v3.19/releases/$ARCH
DEST=/var/lib/havel/images/alpine

[ "$(id -u)" -eq 0 ] || { echo "run as root" >&2; exit 1; }
[ -e "$DEST" ] && { echo "$DEST already exists" >&2; exit 1; }

cd "$(mktemp -d)"
wget "$URL/$FILE" "$URL/$FILE.sha256"

sha256sum -c "$FILE.sha256"           
mkdir -p "$DEST"
tar -xzf "$FILE" -C "$DEST"
