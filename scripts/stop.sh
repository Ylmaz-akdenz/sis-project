#!/usr/bin/env bash
#
# stop.sh - stops and removes the SIS containers and network.
# The database volume is kept, so data survives a restart.
# Week 1: only the structure. Docker steps come in week 2.

set -euo pipefail

log() {
  printf '[%s] %s\n' "$(date '+%H:%M:%S')" "$*"
}

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "stop.sh failed with exit code ${code}"
  fi
}
trap on_exit EXIT

main() {
  log "TODO: remove app container if it exists"
  log "TODO: remove database container if it exists"
  log "TODO: remove network if it exists (volume is kept)"
  log "stop.sh finished"
}

main "$@"
