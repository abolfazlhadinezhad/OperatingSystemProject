#!/usr/bin/env bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
mkdir -p "$root/docs/diagrams/svg" "$root/docs/diagrams/png"
for dot in "$root"/docs/diagrams/source/*.dot; do
  base="$(basename "$dot" .dot)"
  dot -Tsvg "$dot" -o "$root/docs/diagrams/svg/$base.svg"
  dot -Tpng -Gdpi=160 "$dot" -o "$root/docs/diagrams/png/$base.png"
done
