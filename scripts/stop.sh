#!/usr/bin/env bash
#
# stop.sh - stops and removes the SIS containers and network.
# The database volume is kept, so data survives a restart.

set -euo pipefail

# shellcheck source=lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "stop.sh failed with exit code ${code}"
  fi
}
trap on_exit EXIT

main() {
  require_docker
  load_env

  log "TODO: remove ${APP_CONTAINER} if it exists"
  log "TODO: remove ${DB_CONTAINER} if it exists"
  log "TODO: remove network ${NETWORK_NAME} if it exists (volume ${VOLUME_NAME} is kept)"
  log "stop.sh finished"
}

main "$@"
