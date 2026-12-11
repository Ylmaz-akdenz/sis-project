#!/usr/bin/env bash
#
# status.sh - shows the state of the SIS containers, network and volume.

set -euo pipefail

# shellcheck source=lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "status.sh failed with exit code ${code}"
  fi
}
trap on_exit EXIT

container_status() {
  if container_exists "$1"; then
    docker container inspect -f '{{.State.Status}}' "$1"
  else
    echo "not created"
  fi
}

network_status() {
  if network_exists "$1"; then
    local members
    members="$(docker network inspect -f '{{range .Containers}}{{.Name}} {{end}}' "$1")"
    members="${members% }"
    echo "exists (containers: ${members:-none})"
  else
    echo "not created"
  fi
}

volume_status() {
  if volume_exists "$1"; then
    echo "exists"
  else
    echo "not created"
  fi
}

print_row() {
  printf '%-10s %-14s %s\n' "$1" "$2" "$3"
}

main() {
  require_docker
  load_env

  print_row "TYPE" "NAME" "STATUS"
  print_row "container" "$DB_CONTAINER" "$(container_status "$DB_CONTAINER")"
  print_row "container" "$APP_CONTAINER" "$(container_status "$APP_CONTAINER")"
  print_row "network" "$NETWORK_NAME" "$(network_status "$NETWORK_NAME")"
  print_row "volume" "$VOLUME_NAME" "$(volume_status "$VOLUME_NAME")"
  print_row "volume" "$LOG_VOLUME_NAME" "$(volume_status "$LOG_VOLUME_NAME")"
}

main "$@"
