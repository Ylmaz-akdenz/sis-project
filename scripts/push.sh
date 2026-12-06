#!/usr/bin/env bash
#
# push.sh - builds the app image for amd64 and arm64 and pushes it to Docker Hub.
# Run `docker login` first. Two tags are pushed: IMAGE_TAG from .env and latest.

set -euo pipefail

# shellcheck source=lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

PLATFORMS="linux/amd64,linux/arm64"
BUILDER="sis-builder"

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "push.sh failed with exit code ${code}"
    log "If the error is about access, run: docker login"
  fi
}
trap on_exit EXIT

ensure_builder() {
  # The default builder cannot always build for two platforms at once,
  # so a separate buildx builder is used for the multi-platform image.
  if docker buildx inspect "$BUILDER" >/dev/null 2>&1; then
    log "Builder ${BUILDER} already exists"
  else
    docker buildx create --name "$BUILDER" --driver docker-container >/dev/null
    log "Created builder ${BUILDER}"
  fi
}

push_image() {
  local repo="${DOCKERHUB_USER}/${IMAGE_NAME}"

  log "Building ${repo}:${IMAGE_TAG} and ${repo}:latest for ${PLATFORMS}"
  log "The arm64 part runs under emulation, so this can take several minutes"
  docker buildx build \
    --builder "$BUILDER" \
    --platform "$PLATFORMS" \
    -t "$(app_image)" \
    -t "${repo}:latest" \
    --push \
    "$PROJECT_ROOT"
  log "Pushed ${repo}:${IMAGE_TAG} and ${repo}:latest"
}

main() {
  require_docker
  load_env

  ensure_builder
  push_image

  log "Image page: https://hub.docker.com/r/${DOCKERHUB_USER}/${IMAGE_NAME}"
  log "push.sh finished"
}

main "$@"
