#!/usr/bin/env bash
#
# integration_test.sh - runs sis commands against a real PostgreSQL database
# and checks the exit codes and the output.
# It uses its own network and database container, so the real sis-db is not
# touched. Everything it creates is removed at the end.

set -euo pipefail

# shellcheck source=lib.sh
source "$(dirname "${BASH_SOURCE[0]}")/lib.sh"

project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

TEST_NETWORK="sis-test-net"
TEST_DB="sis-test-db"
TEST_IMAGE="sis-test-app"
TEST_DB_NAME="sis_test"
TEST_DB_USER="sis_test"
TEST_DB_PASSWORD="test-only-password"

db_password="$TEST_DB_PASSWORD"
output=""
passed=0
failed=0

remove_test_containers() {
  # -v also removes the anonymous volume of the postgres image
  docker rm -fv "$TEST_DB" >/dev/null 2>&1 || true
  docker network rm "$TEST_NETWORK" >/dev/null 2>&1 || true
}

on_exit() {
  local code=$?
  remove_test_containers
  if [[ $code -ne 0 ]]; then
    log "integration_test.sh failed with exit code ${code}"
  fi
}
trap on_exit EXIT

build_test_image() {
  log "Building the app image"
  docker build -q -t "$TEST_IMAGE" "$project_dir" >/dev/null
}

start_test_db() {
  log "Starting a temporary database (${TEST_DB})"
  remove_test_containers
  docker network create "$TEST_NETWORK" >/dev/null
  docker run -d --name "$TEST_DB" --network "$TEST_NETWORK" \
    -e POSTGRES_DB="$TEST_DB_NAME" \
    -e POSTGRES_USER="$TEST_DB_USER" \
    -e POSTGRES_PASSWORD="$TEST_DB_PASSWORD" \
    postgres:latest >/dev/null

  local waited=0
  until docker exec "$TEST_DB" pg_isready -h 127.0.0.1 \
      -U "$TEST_DB_USER" -d "$TEST_DB_NAME" >/dev/null 2>&1; do
    if [[ $waited -ge 60 ]]; then
      die "The test database was not ready after 60 seconds"
    fi
    sleep 1
    waited=$((waited + 1))
  done
}

# Runs one sis command in a new container connected to the test database.
run_sis() {
  docker run --rm --network "$TEST_NETWORK" \
    -e DB_HOST="$TEST_DB" -e DB_PORT=5432 \
    -e DB_NAME="$TEST_DB_NAME" -e DB_USER="$TEST_DB_USER" \
    -e DB_PASSWORD="$db_password" \
    "$TEST_IMAGE" "$@"
}

record() {
  local name=$1 ok=$2 detail=$3
  if [[ $ok == yes ]]; then
    passed=$((passed + 1))
    log "PASS  ${name}"
  else
    failed=$((failed + 1))
    log "FAIL  ${name}: ${detail}"
    printf '%s\n' "$output"
  fi
}

# expect_code NAME CODE ARGS... - runs "sis ARGS" and checks the exit code.
expect_code() {
  local name=$1 want=$2
  shift 2
  local got=0
  output=$(run_sis "$@" 2>&1) || got=$?
  if [[ $got -eq $want ]]; then
    record "$name" yes ""
  else
    record "$name" no "expected exit code ${want}, got ${got}"
  fi
}

# expect_in_list NAME yes|no TEXT - checks if TEXT is in the "sis list" output.
expect_in_list() {
  local name=$1 want=$2 text=$3
  local found=no
  output=$(run_sis list 2>&1) || true
  if [[ $output == *"$text"* ]]; then
    found=yes
  fi
  if [[ $found == "$want" ]]; then
    record "$name" yes ""
  else
    record "$name" no "expected found=${want} for \"${text}\""
  fi
}

run_tests() {
  expect_code "init creates the table" 0 init
  expect_code "init again is safe" 0 init
  expect_code "ping reaches the database" 0 ping
  expect_code "list on an empty table" 0 list

  expect_code "add a valid student" 0 add --id 1 --name Ali --surname Veli \
    --dept "Computer Engineering" --email ali@school.edu
  expect_code "add a surname with a quote" 0 add --id 2 --name Brian \
    --surname "O'Conner" --dept "Software Engineering" --email brian@school.edu
  expect_in_list "list shows the quoted surname" yes "O'Conner"

  expect_code "add a duplicate id" 2 add --id 1 --name Ayse --surname Kaya \
    --dept Physics --email ayse@school.edu
  expect_code "add a duplicate email" 2 add --id 3 --name Ayse --surname Kaya \
    --dept Physics --email ali@school.edu
  expect_code "add an invalid email" 2 add --id 3 --name Ayse --surname Kaya \
    --dept Physics --email ayse.school.edu
  expect_code "add without --email" 1 add --id 3 --name Ayse --surname Kaya \
    --dept Physics

  expect_code "SQL text is stored as plain text" 0 add --id 4 --name Robert \
    --surname "x'); DROP TABLE students;--" --dept Physics --email bob@school.edu
  expect_in_list "table still exists after the SQL text" yes "DROP TABLE"

  expect_code "update one field" 0 update --id 1 --dept "Electrical Engineering"
  expect_in_list "list shows the new department" yes "Electrical Engineering"
  expect_code "update a missing student" 2 update --id 999 --dept Physics
  expect_code "update without any field" 1 update --id 1

  expect_code "delete a student" 0 delete --id 2
  expect_in_list "deleted student is gone" no "O'Conner"
  expect_code "delete a missing student" 2 delete --id 2

  expect_code "unknown command" 1 enroll

  db_password="wrong-password"
  expect_code "wrong database password" 3 ping
  db_password="$TEST_DB_PASSWORD"
}

require_docker
build_test_image
start_test_db
run_tests

log "${passed} passed, ${failed} failed"
if [[ $failed -ne 0 ]]; then
  exit 1
fi
