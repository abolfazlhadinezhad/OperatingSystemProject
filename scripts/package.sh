#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"; mkdir -p "$root/dist"
git -C "$root" archive --format=zip --prefix=OS-Library-Project/ HEAD -o "$root/dist/OS-Library-Project.zip"
echo "$root/dist/OS-Library-Project.zip"
