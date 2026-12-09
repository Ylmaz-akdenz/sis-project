# sis-project
Student Information System - C++ CLI with PostgreSQL and Docker

## Docker Hub

The app image is public on Docker Hub (linux/amd64 and linux/arm64):
https://hub.docker.com/r/fbu230304015/sis-project-app

    docker pull fbu230304015/sis-project-app:latest

## Scripts

    cp .env.example .env      # first time only
    ./scripts/start.sh        # start PostgreSQL and the app container
    ./sis --help              # run the CLI inside the app container
    ./scripts/status.sh       # show containers, network and volume
    ./scripts/stop.sh         # stop everything, the data volume is kept
    ./scripts/push.sh         # build for amd64 and arm64 and push to Docker Hub
    ./scripts/reset.sh        # delete everything, including the data volume

Full installation and usage docs will be added in INSTALL.md and MANUAL.md.
