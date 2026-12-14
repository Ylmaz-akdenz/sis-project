# SIS - Student Information System

A command-line Student Information System written in C++. It stores student
records in PostgreSQL and runs in two Docker containers. The containers are
managed with Bash scripts (no Docker Compose).

System Programming term project, Fenerbahce University.

## Features

- Add, list, update and delete students (id, name, surname, department, email)
- PostgreSQL access with libpqxx, every change runs in a transaction
- Parameterized queries, so user input is never part of the SQL text
- Input validation with clear error messages and fixed exit codes
- Log file with a timestamp for every command and every error
- Bash scripts to start, stop, reset, check and push the system
- Unit tests (GoogleTest) and integration tests against a real database
- GitHub Actions CI: shellcheck, build and all tests on every push and pull request

## Architecture

~~~text
                      sis-net (private bridge network)
  +-------------------------+              +-------------------------+
  | sis-app                 |     SQL      | sis-db                  |
  | C++ CLI (libpqxx)       | -----------> | postgres:latest         |
  | logs: /var/log/sis      |  port 5432   | data: /var/lib/postgresql|
  +------------+------------+              +------------+------------+
               |                                        |
        sis-app-logs                              sis-db-data
        (named volume)                            (named volume)
~~~

- **sis-db** uses the official `postgres:latest` image. The database files are
  kept in the named volume `sis-db-data`, so the data survives when the
  container is removed.
- **sis-app** is built from the `Dockerfile` in this repository (multi-stage
  build on Ubuntu 24.04, runs as a non-root user). It reaches the database by
  its container name (`DB_HOST=sis-db`) over the network `sis-net`.
- `start.sh` keeps `sis-app` running. The `./sis` script in the project root
  runs each command inside it with `docker exec`.
- All settings (names, passwords, image tag) come from the `.env` file.

## Docker Hub

The application image is public on Docker Hub (linux/amd64 and linux/arm64):

https://hub.docker.com/r/fbu230304015/sis-project-app

Tags: `v1.0`, `latest`

~~~bash
docker pull fbu230304015/sis-project-app:v1.0
~~~

## Requirements

- Docker (Docker Engine on Linux, Docker Desktop on Windows with WSL 2 or macOS)
- Git and Bash

No C++ compiler is needed on your computer. The application is built inside
Docker. See [INSTALL.md](INSTALL.md) for the full setup.

## Quick start

~~~bash
git clone https://github.com/Ylmaz-akdenz/sis-project.git
cd sis-project
./scripts/start.sh

./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001

./scripts/stop.sh
~~~

The first `start.sh` downloads the base images and builds the application, so
it can take a few minutes. It also creates `.env` from `.env.example` if
`.env` does not exist yet.

## Scripts

| Script | What it does |
|---|---|
| `scripts/start.sh` | Creates the network and volumes, starts PostgreSQL, waits for it with `pg_isready`, builds the app image, runs the app container and creates the table. Safe to run more than once. |
| `scripts/stop.sh` | Stops and removes the containers and the network. The volumes and the data are kept. |
| `scripts/reset.sh` | Removes the containers, the network, both volumes and the app images. Asks for confirmation (`--yes` skips it). |
| `scripts/status.sh` | Shows the state of the containers, the network and the volumes. |
| `scripts/push.sh` | Builds the app image for amd64 and arm64 and pushes `v1.0` and `latest` to Docker Hub. |
| `scripts/test.sh` | Runs all tests: unit tests, then integration tests. |

All scripts use `set -euo pipefail`, clean up with `trap` and pass `shellcheck`.

## Commands

| Command | Description |
|---|---|
| `./sis add --id --name --surname --dept --email` | Add a student |
| `./sis list` | List all students |
| `./sis update --id <id> [--name] [--surname] [--dept] [--email]` | Change only the given fields |
| `./sis delete --id <id>` | Delete a student |
| `./sis init` | Create the table (`start.sh` already does this) |
| `./sis ping` | Check the database connection |

Exit codes: `0` ok, `1` usage error, `2` invalid input, `3` database error.
See [MANUAL.md](MANUAL.md) for all options, validation rules, examples and logs.

## Tests

~~~bash
./scripts/test.sh
~~~

- **Unit tests** (`tests/`, GoogleTest + CTest): input validation and option
  parsing. They are built and run in the `test` stage of the Dockerfile.
- **Integration tests** (`scripts/integration_test.sh`): start a temporary
  PostgreSQL container on its own network and run real `sis` commands against
  it (22 checks: CRUD, duplicates, invalid input, a quote in a name, SQL text in
  a value, wrong password). Everything is removed at the end. The real `sis-db`
  is not touched.

## CI

`.github/workflows/ci.yml` runs on every push and pull request to `main` and
`develop`:

- `shellcheck` - checks all scripts
- `build` - builds the application with CMake
- `tests` - runs `./scripts/test.sh`

## Project structure

~~~text
.
|-- .github/workflows/ci.yml   CI pipeline
|-- include/sis/               header files
|-- src/                       C++ source (main, db, validator, options, logger)
|-- tests/                     unit tests
|-- scripts/                   Bash scripts (lib.sh has the shared functions)
|-- sis                        runs a command inside the app container
|-- Dockerfile                 build, test and runtime stages
|-- CMakeLists.txt
|-- .env.example               settings template
|-- README.md, INSTALL.md, MANUAL.md
`-- LICENSE
~~~

## Documentation

- [INSTALL.md](INSTALL.md) - installation on Windows (WSL 2), Ubuntu and macOS
- [MANUAL.md](MANUAL.md) - user manual
- [Wiki](https://github.com/Ylmaz-akdenz/sis-project/wiki) - weekly progress notes and architecture

## References

- libpqxx documentation: https://libpqxx.readthedocs.io/
- PostgreSQL documentation: https://www.postgresql.org/docs/
- Official PostgreSQL Docker image: https://hub.docker.com/_/postgres
- Docker documentation: https://docs.docker.com/
- GoogleTest documentation: https://google.github.io/googletest/
- CMake documentation: https://cmake.org/cmake/help/latest/
- GNU Bash manual: https://www.gnu.org/software/bash/manual/
- ShellCheck: https://www.shellcheck.net/
- GitHub Actions documentation: https://docs.github.com/en/actions
- WSL documentation: https://learn.microsoft.com/en-us/windows/wsl/

## License

See [LICENSE](LICENSE).
