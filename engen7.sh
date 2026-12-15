#!/usr/bin/env bash
# Build EnGen7 inside the Docker dev container from Linux/macOS/WSL.
#   ./engen7.sh editor | module | wii | xprac | gfs | all | clean | shell
cd "$(dirname "$0")"
if [ "${1:-}" = shell ]; then
    exec docker compose run --rm dev bash
fi
exec docker compose run --rm dev engen7 "$@"
