# Student Information System (SIS)

[![CI](https://github.com/Alican112233/student-information-system/actions/workflows/ci.yml/badge.svg?branch=develop)](https://github.com/Alican112233/student-information-system/actions/workflows/ci.yml)

A C++ command-line application that stores student records in PostgreSQL. The application and the database run in two Docker containers on a private network, managed with Bash scripts. Docker Compose is not used.

Individual term project for the System Programming course.

- **Docker Hub image:** https://hub.docker.com/r/alican112233/sis-project-app
- **Installation:** [INSTALL.md](INSTALL.md)
- **User manual:** [MANUAL.md](MANUAL.md)
- **Weekly progress notes:** [Wiki](https://github.com/Alican112233/student-information-system/wiki)

## Features

- Add, list, update and delete students (ID, name, surname, department, e-mail)
- Every write runs in a transaction: commit on success, rollback on any error
- Input is validated before anything is sent to the database
- Clear error messages and a separate exit code for each type of error
- Commands, commits, rollbacks and errors are written to a log file
- 9 unit tests and 8 integration tests (GoogleTest)
- GitHub Actions: ShellCheck, build, tests against PostgreSQL, Docker image build

## Quick start

```bash
git clone https://github.com/Alican112233/student-information-system.git
cd student-information-system
cp .env.example .env        # then set APP_IMAGE and POSTGRES_PASSWORD
./scripts/start.sh

./sis add --id 1001 --name Ali --surname Yilmaz --dept CSE --email ali@school.edu
./sis list
./sis update --id 1001 --email ali.yilmaz@school.edu
./sis delete --id 1001

./scripts/stop.sh
```

## Architecture

```mermaid
flowchart LR
    U["Host: ./sis command"] -- docker exec --> A
    subgraph N["Private bridge network: sis-net"]
        A["sis-app<br/>C++ CLI"] -- "libpqxx, port 5432" --> D["sis-db<br/>PostgreSQL"]
    end
    D --- V[("Volume: sis-pgdata")]
```

- **sis-app** is built from this repository's multi-stage `Dockerfile`. The final image contains only the program and its runtime libraries, and runs as a non-root user.
- **sis-db** uses the official `postgres` image. By default its port is not published on the host.
- **sis-net** lets the application find the database by its container name.
- **sis-pgdata** keeps the data when the containers are removed.

## Scripts

| Script | What it does |
|---|---|
| `scripts/start.sh` | Creates the network and volume, starts PostgreSQL, waits with `pg_isready`, builds the image and starts the application. Safe to run again. |
| `scripts/stop.sh` | Removes the containers and network. **Data is kept.** |
| `scripts/reset.sh` | Removes the containers, network and volume. **All data is deleted.** Asks first unless `--yes` is given. |
| `scripts/status.sh` | Shows containers, network, volume, database readiness and images |
| `scripts/test.sh` | Runs the tests in a container |
| `scripts/push.sh` | Pushes the image to Docker Hub with a version tag and `latest` |

## Tests

```bash
./scripts/start.sh     # integration tests need the database
./scripts/test.sh
```

If the database is not running, only the unit tests run. Integration tests use only IDs 990001-990099 and delete them afterwards.

## Project structure

```
include/, src/        C++ headers and sources
tests/                Unit and integration tests
scripts/              Bash orchestration scripts
sis                   Wrapper that sends commands to the app container
Dockerfile            Stages: build, test, runtime
.github/workflows/    CI pipeline
docs/                 Project plan and Git workflow
```

## Git workflow

Work is done on `feature/*` branches and merged into `develop` with pull requests. `main` holds released versions. See [docs/GIT_WORKFLOW.md](docs/GIT_WORKFLOW.md).

## References

- [libpqxx](https://github.com/jtv/libpqxx): C++ client library for PostgreSQL
- [PostgreSQL documentation](https://www.postgresql.org/docs/) and the [official Docker image](https://hub.docker.com/_/postgres)
- [Docker documentation](https://docs.docker.com/)
- [GoogleTest](https://google.github.io/googletest/)
- [ShellCheck](https://www.shellcheck.net/)

## License

[MIT](LICENSE)
