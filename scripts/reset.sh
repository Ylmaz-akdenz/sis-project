#!/usr/bin/env bash
#
# reset.sh - removes everything the SIS scripts created: the containers,
# the network, the database volume (all data is lost) and the local app images.
# Asks for confirmation first. Use --yes to skip the question.

set -euo pipefail

# shellcheck source=lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "reset.sh failed with exit code ${code}"
  fi
}
trap on_exit EXIT

confirm() {
  local answer
  printf 'This deletes the SIS containers, the network, the volume %s (all student data) and the local images.\n' "$VOLUME_NAME"
  read -r -p "Type 'yes' to continue: " answer
  [[ "$answer" == "yes" ]]
}

remove_volume() {
  # the database volume and the log volume
  local volume
  for volume in "$VOLUME_NAME" "$LOG_VOLUME_NAME"; do
    if volume_exists "$volume"; then
      docker volume rm "$volume" >/dev/null
      log "Removed volume ${volume}"
    else
      log "Volume ${volume} does not exist"
    fi
  done
}

remove_images() {
  local image
  for image in "$(app_image)" "${DOCKERHUB_USER}/${IMAGE_NAME}:latest"; do
    if docker image inspect "$image" >/dev/null 2>&1; then
      docker image rm "$image" >/dev/null
      log "Removed image ${image}"
    else
      log "Image ${image} does not exist"
    fi
  done
}

main() {
  local skip_confirm=false
  case "${1:-}" in
    "") ;;
    --yes) skip_confirm=true ;;
    *) die "Unknown option: $1 (use --yes to skip the confirmation)" ;;
  esac

  require_docker
  load_env

  if [[ "$skip_confirm" == false ]] && ! confirm; then
    log "Cancelled, nothing was removed"
    exit 0
  fi

  # stop.sh removes the containers and the network
  "${PROJECT_ROOT}/scripts/stop.sh"
  remove_volume
  remove_images

  log "reset.sh finished. Run ./scripts/start.sh to start from a clean state"
}

main "$@"
