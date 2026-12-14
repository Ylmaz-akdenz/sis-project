# Installation

This guide shows how to install and run SIS on Windows (WSL 2), Ubuntu and
macOS. The application is built inside Docker, so you do not need a C++
compiler, CMake or libpqxx on your computer.

## Requirements

| Tool | Notes |
|---|---|
| Docker | Docker Desktop on Windows and macOS, Docker Engine on Ubuntu |
| Git | to clone the repository |
| Bash | already included in WSL, Ubuntu and macOS |
| Internet | needed the first time, to download the base images |

## Windows (WSL 2 + Docker Desktop)

1. Install WSL with Ubuntu. Open PowerShell as Administrator and run:

   ~~~powershell
   wsl --install -d Ubuntu
   ~~~

   Restart the computer, then open **Ubuntu** from the Start menu and create
   a Linux user name and password.

2. Install Docker Desktop for Windows from https://docs.docker.com/desktop/
   and start it.

3. In Docker Desktop open **Settings**:
   - **General**: make sure **Use the WSL 2 based engine** is checked.
   - **Resources > WSL integration**: turn on **Ubuntu**, then click
     **Apply & restart**.

4. In the Ubuntu terminal, check that Docker works:

   ~~~bash
   docker version
   docker run --rm hello-world
   ~~~

5. Install Git if it is missing:

   ~~~bash
   sudo apt update && sudo apt install -y git
   ~~~

6. Clone the project inside the Linux home folder (for example `~/projects`),
   **not** under `/mnt/c/...`. Files on the Windows drive can get Windows line
   endings and lose the executable bit, and then the scripts do not run.

Docker Desktop must be running whenever you use the scripts.

## Ubuntu

1. Install Docker Engine as described in
   https://docs.docker.com/engine/install/ubuntu/
2. Allow your user to run Docker without `sudo`, then log out and log in again:

   ~~~bash
   sudo usermod -aG docker "$USER"
   ~~~

3. Check Docker and install Git:

   ~~~bash
   docker run --rm hello-world
   sudo apt update && sudo apt install -y git
   ~~~

## macOS

1. Install Docker Desktop for Mac from https://docs.docker.com/desktop/ and
   start it. Both Intel and Apple Silicon work, the image is built for amd64
   and arm64.
2. Git comes with the Xcode command line tools: `xcode-select --install`

## Get the project

~~~bash
mkdir -p ~/projects && cd ~/projects
git clone https://github.com/Ylmaz-akdenz/sis-project.git
cd sis-project
~~~

## Configuration

All settings are in `.env`. You do not have to create it: `start.sh` copies
`.env.example` to `.env` the first time. `.env` is in `.gitignore`, so your
passwords are never committed.

To use your own passwords, create `.env` and edit it **before the first
start**:

~~~bash
cp .env.example .env
nano .env    # change POSTGRES_PASSWORD and DB_PASSWORD (same value)
~~~

PostgreSQL sets the password only when its data volume is empty. If you change
the password later, run `./scripts/reset.sh` once (this deletes the data) and
then start again.

## First start

~~~bash
./scripts/start.sh
~~~

The first run downloads `postgres:latest` and `ubuntu:24.04` and compiles the
application, so it takes a few minutes. Later runs are much faster. The script
prints one line per step and ends with:

~~~text
start.sh finished. Try: ./sis --help
~~~

## Check the installation

~~~bash
./scripts/status.sh
./sis --version
./sis ping
~~~

`status.sh` should show:

~~~text
TYPE       NAME           STATUS
container  sis-db         running
container  sis-app        running
network    sis-net        exists (containers: sis-db sis-app)
volume     sis-db-data    exists
volume     sis-app-logs   exists
~~~

`./sis --version` prints `sis 1.0.0` and `./sis ping` connects to the database
and prints the PostgreSQL server version.

To run all tests (this also needs Docker only):

~~~bash
./scripts/test.sh
~~~

## Using the image from Docker Hub

The same application image is on Docker Hub:

~~~bash
docker pull fbu230304015/sis-project-app:v1.0
docker run --rm fbu230304015/sis-project-app:v1.0 --help
~~~

While the system is running, the Docker Hub image can also talk to the
database on `sis-net`:

~~~bash
docker run --rm --network sis-net --env-file .env fbu230304015/sis-project-app:v1.0 list
~~~

## Uninstall

~~~bash
./scripts/reset.sh
~~~

This removes the containers, the network, the volumes (all data and logs) and
the application images. After that you can delete the project folder.

## Troubleshooting

| Problem | Solution |
|---|---|
| `Cannot connect to the Docker daemon` | Start Docker Desktop (Windows, macOS) or run `sudo systemctl start docker` (Ubuntu). |
| `permission denied` on `/var/run/docker.sock` | Add your user to the `docker` group (see Ubuntu step 2) and log in again. |
| `/usr/bin/env: 'bash\r': No such file or directory` | The files have Windows line endings. Clone the project again inside WSL, not under `/mnt/c`. |
| `Permission denied` when running `./scripts/start.sh` | The executable bit was lost. Run `chmod +x scripts/*.sh sis` or clone again inside WSL. |
| `start.sh` stops while waiting for PostgreSQL | `start.sh` prints the database logs when it fails. You can also run `docker logs sis-db`. A wrong password after changing `.env` is a common reason (see Configuration). |
| `./sis` fails because `sis-app` is not running | Run `./scripts/start.sh` first. |
