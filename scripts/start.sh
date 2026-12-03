#!/usr/bin/env bash
#
# start.sh - starts the SIS system (PostgreSQL + app container).

set -euo pipefail

# shellcheck source=lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "start.sh failed with exit code ${code}"
  fi
}
trap on_exit EXIT

main() {
  require_docker
  load_env

  log "Project root: ${PROJECT_ROOT}"
  log "TODO: create network ${NETWORK_NAME} and volume ${VOLUME_NAME} if missing"
  log "TODO: start ${DB_CONTAINER} and wait with pg_isready"
  log "TODO: build the app image and run ${APP_CONTAINER}"
  log "start.sh finished"
}

main "$@"
