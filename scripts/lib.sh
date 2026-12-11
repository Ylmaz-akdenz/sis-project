#!/usr/bin/env bash
#
# lib.sh - shared helpers for the SIS scripts.
# Not meant to be run directly. The other scripts load it with `source`.

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ENV_FILE="${PROJECT_ROOT}/.env"

log() {
  printf '[%s] %s\n' "$(date '+%H:%M:%S')" "$*"
}

die() {
  printf '[%s] ERROR: %s\n' "$(date '+%H:%M:%S')" "$*" >&2
  exit 1
}

require_docker() {
  command -v docker >/dev/null 2>&1 || die "docker command not found"
  docker info >/dev/null 2>&1 || die "Docker is not running. Start Docker Desktop first."
}

load_env() {
  [[ -f "$ENV_FILE" ]] || die ".env not found. Create it with: cp .env.example .env"
  set -a
  # shellcheck source=/dev/null
  source "$ENV_FILE"
  set +a
  # older .env files do not have this setting yet
  : "${LOG_VOLUME_NAME:=sis-app-logs}"
}

network_exists() {
  docker network inspect "$1" >/dev/null 2>&1
}

volume_exists() {
  docker volume inspect "$1" >/dev/null 2>&1
}

container_exists() {
  docker container inspect "$1" >/dev/null 2>&1
}

container_running() {
  [[ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null)" == "true" ]]
}

# Full image name, for example fbu230304015/sis-project-app:v0.1
app_image() {
  printf '%s/%s:%s' "$DOCKERHUB_USER" "$IMAGE_NAME" "$IMAGE_TAG"
}
