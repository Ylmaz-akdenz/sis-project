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
    if container_exists "${DB_CONTAINER:-}"; then
      log "Last lines from ${DB_CONTAINER} logs:"
      docker logs --tail 20 "$DB_CONTAINER" || true
    fi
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

start_database() {
  if container_running "$DB_CONTAINER"; then
    log "Container ${DB_CONTAINER} is already running"
  elif container_exists "$DB_CONTAINER"; then
    docker start "$DB_CONTAINER" >/dev/null
    log "Started existing container ${DB_CONTAINER}"
  else
    # PostgreSQL 18+ keeps its data under /var/lib/postgresql (see #17)
    docker run -d \
      --name "$DB_CONTAINER" \
      --network "$NETWORK_NAME" \
      --env-file "$ENV_FILE" \
      -v "${VOLUME_NAME}:/var/lib/postgresql" \
      postgres:latest >/dev/null
    log "Created container ${DB_CONTAINER}"
  fi
}

wait_for_database() {
  local timeout=60
  local waited=0

  log "Waiting for PostgreSQL to accept connections..."
  # -h 127.0.0.1 makes pg_isready use TCP, so it does not answer "ready"
  # while the image is still running its first-time init with a temporary server.
  until docker exec "$DB_CONTAINER" \
      pg_isready -h 127.0.0.1 -U "$POSTGRES_USER" -d "$POSTGRES_DB" >/dev/null 2>&1; do
    if (( waited >= timeout )); then
      die "PostgreSQL was not ready after ${timeout} seconds"
    fi
    sleep 2
    waited=$((waited + 2))
  done
  log "PostgreSQL is ready (waited ${waited}s)"
}

main() {
  require_docker
  load_env

  ensure_network
  ensure_volume
  start_database
  wait_for_database

  log "TODO: build the app image and run ${APP_CONTAINER}"
  log "start.sh finished"
}

main "$@"
