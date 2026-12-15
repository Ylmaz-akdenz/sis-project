# User Manual

This manual explains every command of the `sis` program, the scripts, the
settings and the logs. For installation see [INSTALL.md](INSTALL.md).

## Before you start

Start the system once:

~~~bash
./scripts/start.sh
~~~

After that, run the program with `./sis` from the project folder. `./sis` is a
small script that runs the command inside the running `sis-app` container
(`docker exec sis-app sis ...`). If `sis-app` is not running, run `start.sh`
again.

## Commands

| Command | Description |
|---|---|
| `add` | Add a student |
| `list` | List all students |
| `update` | Change one or more fields of a student |
| `delete` | Delete a student |
| `init` | Create the `students` table if it does not exist |
| `ping` | Check the database connection |
| `--help`, `-h` | Show the help text |
| `--version` | Show the version |

### Options

Options are written as `--name value`:

- Every option can be given only once.
- A value cannot start with `--`.
- Put values with spaces in quotes, for example `--dept "Computer Engineering"`.
- An unknown option, a missing value or a missing required option is a usage
  error (exit code 1).

### add

~~~bash
./sis add --id <id> --name <name> --surname <surname> --dept <department> --email <email>
~~~

All five options are required.

~~~text
$ ./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
Added student 1001 (Ali Yilmaz)
~~~

The id and the email must be unique. Adding the same id or email again gives:

~~~text
Invalid input: a student with id 1001 already exists
~~~

### list

~~~bash
./sis list
~~~

Shows all students ordered by id:

~~~text
ID        NAME           SURNAME        DEPARTMENT               EMAIL
1001      Ali            Yilmaz         CSE                      ali@school.edu
1 student(s)
~~~

If the table is empty it prints `No students found`.

### update

~~~bash
./sis update --id <id> [--name <name>] [--surname <surname>] [--dept <department>] [--email <email>]
~~~

`--id` is required, plus at least one field to change. Only the given fields
change, the others keep their old values. The `updated_at` time is set to the
current time.

~~~text
$ ./sis update --id 1001 --email ali.yilmaz@school.edu
Updated student 1001
~~~

### delete

~~~bash
./sis delete --id <id>
~~~

~~~text
$ ./sis delete --id 1001
Deleted student 1001
$ ./sis delete --id 1001
Invalid input: no student with id 1001
~~~

### init and ping

- `./sis init` creates the `students` table. It is safe to run again, an
  existing table is not changed. `start.sh` runs it automatically.
- `./sis ping` connects to the database and prints the PostgreSQL server
  version. Use it to check the connection.

## Validation rules

| Field | Rules |
|---|---|
| id | digits only, greater than 0, at most 9 digits |
| name, surname | required, at most 50 characters, no digits |
| department | required, at most 100 characters |
| email | required, at most 100 characters, no spaces, exactly one `@` (not at the start), a `.` after the `@` (not right after it), cannot end with `.` |

Example:

~~~text
$ ./sis add --id 1002 --name Ali --surname Yilmaz --dept CSE --email wrong-email
Invalid input: email must look like name@example.com
~~~

## Exit codes

| Code | Meaning | Examples |
|---|---|---|
| 0 | Success | the command worked |
| 1 | Usage error | unknown command, unknown option, missing option or value |
| 2 | Invalid input | a value breaks a validation rule, duplicate id or email, no student with this id |
| 3 | Database error | the database cannot be reached, wrong password |

Check the exit code of the last command with `echo $?`:

~~~text
$ ./sis delete --id 9999
Invalid input: no student with id 9999
$ echo $?
2
~~~

Errors are printed to stderr and start with `Usage error:`, `Invalid input:` or
`Database error:`.

## Data safety

- All SQL statements use parameters (`$1`, `$2`, ...). The values typed by the
  user are sent separately from the SQL text, so a value like
  `x'); DROP TABLE students;--` is saved as normal text.
- Every change runs in a transaction. If something fails, the transaction is
  not committed and nothing is changed.
- `update` first locks the student row with `SELECT ... FOR UPDATE`, then
  writes the new values and commits. If the student does not exist, the
  transaction is rolled back.

### Table

~~~text
students
  id          INTEGER       PRIMARY KEY, must be > 0
  name        VARCHAR(50)   NOT NULL
  surname     VARCHAR(50)   NOT NULL
  department  VARCHAR(100)  NOT NULL
  email       VARCHAR(100)  NOT NULL, UNIQUE
  created_at  TIMESTAMP     set when the student is added
  updated_at  TIMESTAMP     set when the student is added or updated
~~~

## Logs

Every command is written to `/var/log/sis/sis.log` inside `sis-app`: first the
command itself (`run: sis ...`), then the result as an `INFO` or `ERROR` line
with a timestamp. Times are in UTC.

The log folder is the named volume `sis-app-logs`, so the log is kept when
`sis-app` is recreated by `start.sh` or removed by `stop.sh`. Only `reset.sh`
deletes it.

~~~bash
docker exec sis-app cat /var/log/sis/sis.log       # whole log
docker exec sis-app tail -n 20 /var/log/sis/sis.log  # last 20 lines
docker exec sis-app tail -f /var/log/sis/sis.log     # follow new lines (Ctrl+C to stop)
~~~

## Scripts

| Script | Description |
|---|---|
| `./scripts/start.sh` | Creates `.env` from `.env.example` if needed, creates the network and the volumes, starts PostgreSQL, waits until `pg_isready` reports it is ready, builds the app image, recreates `sis-app` and runs `sis init`. Running it again skips what already exists. If a step fails, it removes a half-started `sis-app` and prints the database logs. |
| `./scripts/stop.sh` | Removes `sis-app`, stops `sis-db` (waits up to 30 seconds for a clean shutdown) and removes it, then removes the network. The volumes are kept, so the data is still there after the next `start.sh`. |
| `./scripts/reset.sh` | Runs `stop.sh`, then removes the volumes `sis-db-data` and `sis-app-logs` and the app images. **All data is deleted.** It asks `Type 'yes' to continue:`, any other answer cancels. `./scripts/reset.sh --yes` skips the question. |
| `./scripts/status.sh` | Shows the state of both containers, the network and both volumes. |
| `./scripts/push.sh` | Builds the image for `linux/amd64` and `linux/arm64` with `docker buildx` and pushes `IMAGE_TAG` and `latest` to Docker Hub. Log in first with `docker login`. |
| `./scripts/test.sh` | Runs the unit tests (the `test` stage of the Dockerfile), then the integration tests. Exit code 0 means all tests passed. |
| `./scripts/integration_test.sh` | Runs only the integration tests on a temporary database (`sis-test-db` on `sis-test-net`). It does not touch `sis-db` and removes everything it created. |

## Settings (.env)

| Variable | Default | Description |
|---|---|---|
| `NETWORK_NAME` | `sis-net` | Docker network |
| `VOLUME_NAME` | `sis-db-data` | volume for the database files |
| `LOG_VOLUME_NAME` | `sis-app-logs` | volume for the log file |
| `DB_CONTAINER` | `sis-db` | PostgreSQL container |
| `APP_CONTAINER` | `sis-app` | application container |
| `POSTGRES_USER`, `POSTGRES_PASSWORD`, `POSTGRES_DB` | `sis_user`, `change_me`, `sis_db` | used by PostgreSQL when the volume is created |
| `DB_HOST`, `DB_PORT`, `DB_NAME`, `DB_USER`, `DB_PASSWORD` | `sis-db`, `5432`, `sis_db`, `sis_user`, `change_me` | used by the application, must match the values above |
| `DOCKERHUB_USER`, `IMAGE_NAME`, `IMAGE_TAG` | `fbu230304015`, `sis-project-app`, `v1.0` | name of the app image |

Write values without quotes and without spaces.

## Example session

~~~bash
./scripts/start.sh
./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis add --id 1002 --name Ayse --surname Kaya --dept "Computer Engineering" --email ayse@school.edu
./sis list
./sis update --id 1002 --dept "Software Engineering"
./sis delete --id 1001

./scripts/stop.sh      # containers and network are removed
./scripts/start.sh     # start again
./sis list             # student 1002 is still there, it is stored in the volume

./scripts/status.sh
docker exec sis-app tail -n 10 /var/log/sis/sis.log
~~~
