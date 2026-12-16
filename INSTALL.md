# Installation Guide

Docker builds and runs everything, so a C++ compiler or PostgreSQL is not needed on the host.

## Requirements

- Ubuntu 24.04 (native, virtual machine or WSL2)
- Git and Docker
- An internet connection for the first start

## 1. Install Git and Docker

```bash
sudo apt update
sudo apt install -y git docker.io
sudo usermod -aG docker "$USER"
```

Log out and log in again so the group change takes effect. Then check that Docker works without `sudo`:

```bash
docker info
```

If the daemon is not running, start it with `sudo service docker start`.

## 2. Get the project

```bash
git clone https://github.com/Alican112233/student-information-system.git
cd student-information-system
```

## 3. Configure

```bash
cp .env.example .env
nano .env
```

| Variable | Meaning |
|---|---|
| `APP_IMAGE` | Image name, for example `alican112233/sis-project-app` |
| `APP_VERSION` | Image version tag |
| `POSTGRES_PASSWORD` | Database password. Change it before the first start. |
| `DB_HOST_PORT` | Optional. Publishes the database on this port of the host (localhost only). |
| `DB_READY_TIMEOUT` | How many seconds `start.sh` waits for the database |

The other values can stay as they are. `.env` is ignored by Git, so the password is not committed.

## 4. Start and check

```bash
./scripts/start.sh
./sis ping
./scripts/status.sh
```

The first start downloads images and compiles the application, so it takes a few minutes. Later starts use the cache. See [MANUAL.md](MANUAL.md) for the commands.

## 5. Stop or remove

```bash
./scripts/stop.sh     # removes containers and network, keeps the data
./scripts/reset.sh    # also deletes the volume with all student data
```

## Troubleshooting

| Problem | Solution |
|---|---|
| `Docker daemon is not reachable` | Run `sudo service docker start`. If you just joined the `docker` group, log out and in again. |
| `password authentication failed` | The password in `.env` was changed after the first start. PostgreSQL sets it only when the volume is created. Restore the old password, or run `./scripts/reset.sh` (deletes all data) and start again. |
| `App container sis-app is not running` | Run `./scripts/start.sh` |
| `PostgreSQL was not ready after 60s` | Read the printed database logs. On a slow machine, increase `DB_READY_TIMEOUT` in `.env`. |

## Optional: build without Docker

```bash
sudo apt install -y build-essential cmake pkg-config libpqxx-dev libgtest-dev
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

Integration tests are skipped unless `DB_HOST`, `DB_PORT`, `DB_NAME`, `DB_USER` and `DB_PASSWORD` point to a PostgreSQL server.
