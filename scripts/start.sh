#!/usr/bin/env bash
#
# start.sh - starts the SIS system (PostgreSQL + app container).
# Safe to run more than once: the network, volume and database are reused.
# The app container is recreated each time so it runs the newly built image.

set -euo pipefail

# shellcheck source=lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

# Becomes 1 once this run has created the app container. If a later step
# fails, on_exit removes that container. sis-db is kept so its logs can be read.
app_created=0

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "start.sh failed with exit code ${code}"
    if container_exists "${DB_CONTAINER:-}"; then
      log "Last lines from ${DB_CONTAINER} logs:"
      docker logs --tail 20 "$DB_CONTAINER" || true
    fi
    if [[ $app_created -eq 1 ]]; then
      docker rm -f "$APP_CONTAINER" >/dev/null 2>&1 || true
      log "Removed half-started container ${APP_CONTAINER}"
    fi
  fi
}
trap on_exit EXIT

ensure_env_file() {
  # On a fresh clone there is no .env yet, so start with the example values
  if [[ ! -f "$ENV_FILE" ]]; then
    cp "${PROJECT_ROOT}/.env.example" "$ENV_FILE"
    log "Created .env from .env.example (default settings)"
  fi
}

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

build_app_image() {
  log "Building image $(app_image) (first build can take a few minutes)..."
  docker build -q -t "$(app_image)" "$PROJECT_ROOT" >/dev/null
  log "Image $(app_image) is ready"
}

start_app() {
  # The app container keeps no data (that lives in the sis-db volume),
  # so it is safe to recreate it with the image that was just built.
  if container_exists "$APP_CONTAINER"; then
    docker rm -f "$APP_CONTAINER" >/dev/null
    log "Removed old container ${APP_CONTAINER}"
  fi

  # The app container stays up with `sleep infinity` so ./sis can run
  # commands in it with docker exec (see #7). --init lets it stop quickly.
  docker run -d --init \
    --name "$APP_CONTAINER" \
    --network "$NETWORK_NAME" \
    --env-file "$ENV_FILE" \
    -v "${LOG_VOLUME_NAME}:/var/log/sis" \
    --entrypoint sleep \
    "$(app_image)" infinity >/dev/null
  app_created=1
  log "Created container ${APP_CONTAINER}"
}

check_app_network() {
  if docker exec "$APP_CONTAINER" getent hosts "$DB_HOST" >/dev/null; then
    log "${APP_CONTAINER} can reach ${DB_HOST} on ${NETWORK_NAME}"
  else
    die "${APP_CONTAINER} cannot resolve ${DB_HOST} on ${NETWORK_NAME}"
  fi
}

init_database() {
  # sis init uses CREATE TABLE IF NOT EXISTS, so it is safe on every start
  docker exec "$APP_CONTAINER" sis init >/dev/null
  log "Table students is ready"
}

main() {
  require_docker
  ensure_env_file
  load_env

  ensure_network
  ensure_volume
  start_database
  wait_for_database

  build_app_image
  start_app
  check_app_network
  init_database

  log "start.sh finished. Try: ./sis --help"
}

main "$@"
