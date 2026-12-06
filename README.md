# Student Information System (SIS)

An individual System Programming term project developed in C++.

The goal is to build a command-line Student Information System using PostgreSQL and Docker containers.

## Planned Features

- Add, list, update and delete student records
- PostgreSQL database integration
- Transaction management
- Input validation and error handling
- Logging
- Bash-based Docker container management

## Technologies

- C++
- PostgreSQL
- Docker
- Bash
- CMake
- Git and GitHub

## Project Structure

- `src/` - C++ source files
- `include/` - Header files
- `tests/` - Test files
- `scripts/` - Bash scripts
- `docs/` - Project documentation

## Project Timeline

| Week | Topic | Deadline |
|---|---|---|
| Week 1 | Setup and Planning | December 1, 2026 |
| Week 2 | Docker and Bash | December 8, 2026 |
| Week 3 | Application, Testing and Submission | December 18, 2026 |

## Project Status

**Current Phase:** Week 2 - Docker and Bash

## Repository

https://github.com/Alican112233/student-information-system

## Docker Hub

Application image: https://hub.docker.com/r/alican112233/sis-project-app

```bash
docker pull alican112233/sis-project-app:latest
```

## Quick Start

```bash
cp .env.example .env          # set APP_IMAGE and the database password
./scripts/start.sh            # network + volume + PostgreSQL + app container
./sis ping                    # check the app can reach the database
./scripts/status.sh           # show containers, network, volume
./scripts/stop.sh             # stop and remove containers (data is kept)
```

Docker Compose is not used; containers are orchestrated with the Bash scripts in `scripts/`.
