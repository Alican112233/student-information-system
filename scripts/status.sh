#!/usr/bin/env bash
# status.sh - Shows the state of SIS containers, network, volume and images.
# Read-only: changes nothing.
#
# Usage: ./scripts/status.sh [-h|--help]

set -Eeuo pipefail

# shellcheck source=SCRIPTDIR/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error ${LINENO}' ERR

if [[ "${1:-}" == "-h" || "${1:-}" == "--help" ]]; then
    echo "Usage: $(basename "$0")   - show container / network / volume / image status"
    exit 0
fi

section() { printf '\n\033[1m== %s ==\033[0m\n' "$*"; }

show_container() {
    local name="$1"
    if container_exists "${name}"; then
        docker container inspect -f \
            '{{.Name}}  state={{.State.Status}}  image={{.Config.Image}}  started={{.State.StartedAt}}' \
            "${name}" | sed 's|^/||'
    else
        echo "${name}  state=not created"
    fi
}

main() {
    load_env
    require_docker

    section "Containers"
    show_container "${DB_CONTAINER}"
    show_container "${APP_CONTAINER}"

    section "Network"
    if network_exists "${NETWORK_NAME}"; then
        docker network inspect -f \
            '{{.Name}}  driver={{.Driver}}  connected={{range .Containers}}{{.Name}} {{end}}' \
            "${NETWORK_NAME}"
    else
        echo "${NETWORK_NAME}  not created"
    fi

    section "Volume"
    if volume_exists "${VOLUME_NAME}"; then
        docker volume inspect -f '{{.Name}}  driver={{.Driver}}  mountpoint={{.Mountpoint}}' "${VOLUME_NAME}"
    else
        echo "${VOLUME_NAME}  not created"
    fi

    section "Database readiness"
    if container_running "${DB_CONTAINER}"; then
        if docker exec "${DB_CONTAINER}" pg_isready -h 127.0.0.1 -U "${POSTGRES_USER}" -d "${POSTGRES_DB}"; then
            :
        else
            echo "PostgreSQL is running but not accepting connections yet."
        fi
    else
        echo "PostgreSQL container is not running."
    fi

    section "Application images"
    if ! docker image ls "${APP_IMAGE}" \
            --format '{{.Repository}}:{{.Tag}}  id={{.ID}}  size={{.Size}}  created={{.CreatedSince}}' \
            | grep . ; then
        echo "No local image named ${APP_IMAGE}"
    fi
    echo
}

main "$@"
