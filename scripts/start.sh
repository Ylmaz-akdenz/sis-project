#!/usr/bin/env bash
#
# start.sh - starts the SIS system (PostgreSQL + app container).
# Week 1: only the structure. Docker steps come in week 2.

set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"

log() {
  printf '[%s] %s\n' "$(date '+%H:%M:%S')" "$*"
}

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "start.sh failed with exit code ${code}"
  fi
}
trap on_exit EXIT

main() {
  log "Project root: ${PROJECT_ROOT}"
  log "TODO: create network and volume if missing"
  log "TODO: start PostgreSQL and wait with pg_isready"
  log "TODO: build the app image and run the app container"
  log "start.sh finished"
}

main "$@"
