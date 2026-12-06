#!/usr/bin/env bash
#
# stop.sh - stops and removes the SIS containers and network.
# The database volume is kept, so the data is still there after the next start.
# Safe to run when nothing is running.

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

remove_app() {
  if container_exists "$APP_CONTAINER"; then
    docker rm -f "$APP_CONTAINER" >/dev/null
    log "Removed container ${APP_CONTAINER}"
  else
    log "Container ${APP_CONTAINER} does not exist"
  fi
}

remove_database() {
  if ! container_exists "$DB_CONTAINER"; then
    log "Container ${DB_CONTAINER} does not exist"
    return
  fi
  if container_running "$DB_CONTAINER"; then
    # docker stop lets PostgreSQL shut down cleanly before the container
    # is removed. If it takes longer than 30 seconds, docker kills it.
    log "Stopping ${DB_CONTAINER}..."
    docker stop -t 30 "$DB_CONTAINER" >/dev/null
  fi
  docker rm "$DB_CONTAINER" >/dev/null
  log "Removed container ${DB_CONTAINER}"
}

remove_network() {
  if network_exists "$NETWORK_NAME"; then
    docker network rm "$NETWORK_NAME" >/dev/null
    log "Removed network ${NETWORK_NAME}"
  else
    log "Network ${NETWORK_NAME} does not exist"
  fi
}

main() {
  require_docker
  load_env

  remove_app
  remove_database
  remove_network

  log "Volume ${VOLUME_NAME} is kept, the data will be there after ./scripts/start.sh"
  log "stop.sh finished"
}

main "$@"
