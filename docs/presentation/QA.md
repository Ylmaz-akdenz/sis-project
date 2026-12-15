# Q&A Preparation

Expected questions about the project and short answers.

## Docker, network and volumes

**1. Why are there two containers?**
One container runs the PostgreSQL database (official `postgres:latest` image),
the other runs my C++ application (built from my Dockerfile).

**2. How does the application connect to the database?**
Both containers are on the private network `sis-net`. On this network a
container can be reached by its name, so the app connects to `sis-db`.

**3. What happens to the data when the containers are removed?**
The data is stored in the named volume `sis-db-data`. `stop.sh` removes the
containers but keeps the volume, so the data comes back after `start.sh`.
Only `reset.sh` deletes the volume.

## Bash scripts

**4. What does `start.sh` do?**
It creates the network and the volumes, starts PostgreSQL, waits until the
database is ready, builds the application image, starts the application
container and creates the table.

**5. What does idempotent mean here?**
`start.sh` can run many times without errors. It checks what already exists
and skips it. Only the app container is recreated, so it always uses the
newest image.

**6. How does `start.sh` wait for the database?**
It runs `pg_isready` every 2 seconds until PostgreSQL accepts connections,
for at most 60 seconds.

**7. What do `set -euo pipefail` and `trap` do?**
The script stops at the first error or at an unset variable. `trap` runs a
cleanup function when the script exits.

## C++ and the database

**8. How do you prevent SQL injection?**
I use parameterized queries (`exec_params` with `$1`, `$2`, ...). The user
input is sent separately from the SQL, so it is never run as SQL.

**9. Where do you use transactions?**
Every change runs in a transaction and is saved with `commit()`. If something
fails before the commit, nothing is changed. `update` first locks the row with
`SELECT ... FOR UPDATE`.

**10. What do the exit codes mean?**
`0` success, `1` usage error, `2` invalid input, `3` database error.

## Tests, CI and Docker Hub

**11. How do you test the project?**
`./scripts/test.sh` runs unit tests (GoogleTest, for validation and option
parsing) and integration tests (real commands against a temporary database).
GitHub Actions runs the same tests on every push and pull request.

**12. Where is the Docker Hub image?**
`fbu230304015/sis-project-app` with the tags `v1.0` and `latest`. It is built
and pushed with `push.sh`.
