#!/usr/bin/env bash
# start.sh - Brings up the Student Information System.
#
#   1. Creates the private bridge network      (skipped if it exists)
#   2. Creates the named volume for PostgreSQL (skipped if it exists)
#   3. Starts the PostgreSQL container         (reused if already running)
#   4. Waits until the database is ready (pg_isready)
#   5. Builds the C++ application image
#   6. Runs the application container on the same network
#   7. Verifies app -> database connectivity (sis ping)
#
# The script is idempotent: running it twice leaves the system in the same state.
#
# Usage: ./scripts/start.sh [--skip-build] [-h|--help]

set -Eeuo pipefail

# shellcheck source=SCRIPTDIR/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

SKIP_BUILD=0
APP_CREATED_THIS_RUN=0

usage() {
    cat <<EOF
Usage: $(basename "$0") [--skip-build] [-h|--help]

  --skip-build   Do not rebuild the application image (use the existing one)
  -h, --help     Show this help
EOF
}

cleanup() {
    local exit_code=$?
    if [[ ${exit_code} -ne 0 ]]; then
        # Do not leave a half-configured app container behind.
        if [[ ${APP_CREATED_THIS_RUN} -eq 1 ]] && container_exists "${APP_CONTAINER}"; then
            log_warn "Cleaning up app container created during this failed run..."
            docker rm -f "${APP_CONTAINER}" >/dev/null 2>&1 || true
        fi
        log_error "start.sh did not complete. Check the messages above, or run ./scripts/status.sh"
    fi
}
trap 'on_error ${LINENO}' ERR
trap cleanup EXIT

parse_args() {
    while [[ $# -gt 0 ]]; do
        case "$1" in
            --skip-build) SKIP_BUILD=1 ;;
            -h|--help)    usage; exit 0 ;;
            *)            log_error "Unknown option: $1"; usage; exit 2 ;;
        esac
        shift
    done
}

create_network() {
    if network_exists "${NETWORK_NAME}"; then
        log_ok "Network ${NETWORK_NAME} already exists."
    else
        log_info "Creating bridge network ${NETWORK_NAME}..."
        docker network create --driver bridge "${NETWORK_NAME}" >/dev/null
        log_ok "Network ${NETWORK_NAME} created."
    fi
}

create_volume() {
    if volume_exists "${VOLUME_NAME}"; then
        log_ok "Volume ${VOLUME_NAME} already exists (data is preserved)."
    else
        log_info "Creating volume ${VOLUME_NAME}..."
        docker volume create "${VOLUME_NAME}" >/dev/null
        log_ok "Volume ${VOLUME_NAME} created."
    fi
}

start_database() {
    if container_running "${DB_CONTAINER}"; then
        log_ok "PostgreSQL container ${DB_CONTAINER} is already running."
        return
    fi

    if container_exists "${DB_CONTAINER}"; then
        log_info "Starting existing PostgreSQL container ${DB_CONTAINER}..."
        docker start "${DB_CONTAINER}" >/dev/null
        log_ok "PostgreSQL container started."
        return
    fi

    log_info "Creating PostgreSQL container ${DB_CONTAINER} (${POSTGRES_IMAGE})..."
    local -a port_args=()
    if [[ -n "${DB_HOST_PORT}" ]]; then
        # Optional: expose the DB on the host for debugging (e.g. DB_HOST_PORT=5433)
        port_args=(-p "127.0.0.1:${DB_HOST_PORT}:5432")
    fi

    # The volume is mounted at /var/lib/postgresql. This works for postgres 18+
    # (data in /var/lib/postgresql/<version>/docker) and older versions
    # (data in /var/lib/postgresql/data) alike.
    docker run -d \
        --name "${DB_CONTAINER}" \
        --network "${NETWORK_NAME}" \
        -e POSTGRES_USER="${POSTGRES_USER}" \
        -e POSTGRES_PASSWORD="${POSTGRES_PASSWORD}" \
        -e POSTGRES_DB="${POSTGRES_DB}" \
        -v "${VOLUME_NAME}:/var/lib/postgresql" \
        "${port_args[@]}" \
        "${POSTGRES_IMAGE}" >/dev/null
    log_ok "PostgreSQL container created."
}

wait_for_database() {
    log_info "Waiting for PostgreSQL to accept connections (timeout ${DB_READY_TIMEOUT}s)..."
    local elapsed=0
    # -h 127.0.0.1 forces a TCP check. During first-time initialisation the
    # image runs a temporary server on the unix socket only, so a socket check
    # could report "ready" too early.
    until docker exec "${DB_CONTAINER}" \
            pg_isready -h 127.0.0.1 -p 5432 -U "${POSTGRES_USER}" -d "${POSTGRES_DB}" >/dev/null 2>&1; do
        if (( elapsed >= DB_READY_TIMEOUT )); then
            printf '\n'
            log_error "PostgreSQL was not ready after ${DB_READY_TIMEOUT}s. Last logs:"
            docker logs --tail 20 "${DB_CONTAINER}" >&2 || true
            exit 1
        fi
        sleep 1
        elapsed=$((elapsed + 1))
        printf '.'
    done
    if (( elapsed > 0 )); then printf '\n'; fi
    log_ok "PostgreSQL is ready (${elapsed}s)."
}

build_app_image() {
    if [[ ${SKIP_BUILD} -eq 1 ]]; then
        if ! docker image inspect "${APP_IMAGE}:${APP_VERSION}" >/dev/null 2>&1; then
            log_error "--skip-build given but image ${APP_IMAGE}:${APP_VERSION} does not exist."
            exit 1
        fi
        log_info "Skipping image build (--skip-build)."
        return
    fi
    log_info "Building application image ${APP_IMAGE}:${APP_VERSION}..."
    docker build \
        -t "${APP_IMAGE}:${APP_VERSION}" \
        -t "${APP_IMAGE}:latest" \
        "${PROJECT_ROOT}"
    log_ok "Image built."
}

run_app_container() {
    local wanted_image current_image
    wanted_image="$(docker image inspect -f '{{.Id}}' "${APP_IMAGE}:${APP_VERSION}")"

    if container_exists "${APP_CONTAINER}"; then
        # The image ID is stored as a label when the container is created, so the
        # comparison works with both the classic and the containerd image store.
        current_image="$(docker container inspect -f '{{index .Config.Labels "sis.image-id"}}' "${APP_CONTAINER}")"
        if [[ "${current_image}" == "${wanted_image}" ]] && container_running "${APP_CONTAINER}"; then
            log_ok "App container ${APP_CONTAINER} is already running the latest image."
            return
        fi
        log_info "App container is outdated or stopped, recreating..."
        docker rm -f "${APP_CONTAINER}" >/dev/null
    fi

    log_info "Starting app container ${APP_CONTAINER}..."
    # The app is a CLI, so the container stays alive as an execution
    # environment and commands are sent to it with: ./sis <command>
    # --init gives a proper PID 1 so 'docker stop' is instant.
    docker run -d --init \
        --name "${APP_CONTAINER}" \
        --network "${NETWORK_NAME}" \
        --label "sis.image-id=${wanted_image}" \
        -e DB_HOST="${DB_CONTAINER}" \
        -e DB_PORT="${DB_PORT}" \
        -e DB_NAME="${POSTGRES_DB}" \
        -e DB_USER="${POSTGRES_USER}" \
        -e DB_PASSWORD="${POSTGRES_PASSWORD}" \
        --entrypoint sleep \
        "${APP_IMAGE}:${APP_VERSION}" infinity >/dev/null
    APP_CREATED_THIS_RUN=1
    log_ok "App container started."
}

verify_connectivity() {
    log_info "Checking app -> database connection over ${NETWORK_NAME}..."
    if docker exec "${APP_CONTAINER}" sis ping; then
        log_ok "Application can reach the database."
    else
        log_error "Application could not connect to the database."
        exit 1
    fi
}

main() {
    parse_args "$@"
    load_env
    require_docker

    create_network
    create_volume
    start_database
    wait_for_database
    build_app_image
    run_app_container
    verify_connectivity

    echo
    log_ok "SIS is up. Try:  ./sis ping   |   ./scripts/status.sh   |   ./scripts/stop.sh"
}

main "$@"
