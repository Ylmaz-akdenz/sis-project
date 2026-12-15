# Demo Script

Steps for the live demo. All commands run from the project folder in the
Ubuntu (WSL) terminal.

## 0. Before the presentation

- Docker Desktop is running.
- The images are already on the laptop (`./scripts/start.sh` was run before),
  so the demo also works without internet.
- Start from a clean state:

~~~bash
./scripts/reset.sh --yes
~~~

## 1. Start the system

~~~bash
./scripts/start.sh
~~~

Shows: the network `sis-net` and the volumes are created, PostgreSQL starts,
the script waits with `pg_isready`, the image is built, `sis-app` starts and
the `students` table is created.

~~~bash
./scripts/start.sh
~~~

Shows: the second run does not fail. Things that already exist are skipped
(idempotent).

## 2. Containers, network and volumes

~~~bash
./scripts/status.sh
docker network inspect sis-net --format '{{range .Containers}}{{.Name}} {{end}}'
docker volume ls --filter name=sis-db --filter name=sis-app
~~~

Shows: both containers are on the private network `sis-net`. The app reaches
the database by its name `sis-db`. The data and the logs are in named volumes.

## 3. CRUD cycle

~~~bash
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis list
./sis delete --id 1001
./sis list
~~~

## 4. Validation, errors and exit codes

~~~bash
./sis add --id 1002 --name Brian --surname "O'Conner" --dept "Computer Engineering" --email brian@school.edu
./sis list
./sis add --id 1002 --name Ayse --surname Kaya --dept CSE --email ayse@school.edu
echo $?
./sis add --id 1003 --name Ayse --surname Kaya --dept CSE --email wrong-email
echo $?
./sis delete --id 9999
echo $?
./sis enroll
echo $?
~~~

Shows: a quote in a name is saved correctly (parameterized query). A duplicate
id, an invalid email and a missing student give exit code 2. An unknown command
gives exit code 1.

## 5. The data stays in the volume

~~~bash
./scripts/stop.sh
./scripts/status.sh
./scripts/start.sh
./sis list
~~~

Shows: `stop.sh` removes the containers and the network but keeps the volumes.
After `start.sh` student 1002 is still in the list.

## 6. Logs

~~~bash
docker exec sis-app tail -n 10 /var/log/sis/sis.log
~~~

Shows: every command and its result with a timestamp (UTC).

## 7. Tests

~~~bash
./scripts/test.sh
~~~

Shows: the unit tests and the 22 integration checks pass. The same script runs
in GitHub Actions.

## 8. Code, if asked

- `src/db.cpp`: parameterized queries (`exec_params`) and the `update`
  transaction with `SELECT ... FOR UPDATE`
- `src/validator.cpp`: input validation
- `scripts/start.sh`: the `pg_isready` wait loop and the `trap` cleanup
- `Dockerfile`: build, test and runtime stages

## 9. End

~~~bash
./scripts/stop.sh
~~~

## If something goes wrong

| Problem | What to do |
|---|---|
| Docker is not running | Start Docker Desktop and wait until it is ready |
| `start.sh` fails | Read the database logs it prints, or run `docker logs sis-db` |
| Need a clean start | `./scripts/reset.sh --yes`, then `./scripts/start.sh` |
