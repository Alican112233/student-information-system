#!/usr/bin/env bash
# stop.sh - Stops and removes the SIS containers and network.
# The database volume is kept, so student data survives a stop/start cycle.
# Use ./scripts/reset.sh to delete the volume as well.
#
# Safe to run multiple times.
#
# Usage: ./scripts/stop.sh [-h|--help]

set -Eeuo pipefail

# shellcheck source=SCRIPTDIR/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error ${LINENO}' ERR

if [[ "${1:-}" == "-h" || "${1:-}" == "--help" ]]; then
    echo "Usage: $(basename "$0")   - stop and remove containers and network (volume is kept)"
    exit 0
fi

main() {
    load_env
    require_docker

    # App first, so nothing is still talking to the DB.
    remove_container "${APP_CONTAINER}"
    remove_container "${DB_CONTAINER}"
    remove_network "${NETWORK_NAME}"

    if volume_exists "${VOLUME_NAME}"; then
        log_info "Volume ${VOLUME_NAME} kept (run ./scripts/reset.sh to delete data)."
    fi
    log_ok "SIS stopped."
}

main "$@"
