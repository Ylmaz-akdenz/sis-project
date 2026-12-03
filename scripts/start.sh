#!/usr/bin/env bash
#
# start.sh - starts the SIS system (PostgreSQL + app container).
# Safe to run more than once: existing resources are reused.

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

ensure_network() {
  if network_exists "$NETWORK_NAME"; then
    log "Network ${NETWORK_NAME} already exists"
  else
    docker network create --driver bridge "$NETWORK_NAME" >/dev/null
    log "Created network ${NETWORK_NAME}"
  fi
}

ensure_volume() {
  if volume_exists "$VOLUME_NAME"; then
    log "Volume ${VOLUME_NAME} already exists"
  else
    docker volume create "$VOLUME_NAME" >/dev/null
    log "Created volume ${VOLUME_NAME}"
  fi
}

main() {
  require_docker
  load_env

  ensure_network
  ensure_volume

  log "TODO: start ${DB_CONTAINER} and wait with pg_isready"
  log "TODO: build the app image and run ${APP_CONTAINER}"
  log "start.sh finished"
}

main "$@"
