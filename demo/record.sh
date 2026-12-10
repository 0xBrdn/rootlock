#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
make build

vhs demo/containment.tape
vhs demo/exfiltration.tape