#!/usr/bin/env bash
#
# test.sh - runs all tests: the unit tests (the "test" stage of the
# Dockerfile) and the integration tests. Only Docker is needed.

set -euo pipefail

# shellcheck source=lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

on_exit() {
  local code=$?
  if [[ $code -ne 0 ]]; then
    log "test.sh failed with exit code ${code}"
  fi
}
trap on_exit EXIT

project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

require_docker

log "Building and running the unit tests"
docker build --target test --progress=plain "$project_dir"
log "All unit tests passed"

log "Running the integration tests"
"$project_dir/scripts/integration_test.sh"
log "All tests passed"
