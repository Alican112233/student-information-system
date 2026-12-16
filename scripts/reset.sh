#!/usr/bin/env bash
# reset.sh - Removes the SIS containers, network AND the database volume.
# All student data is deleted. Use ./scripts/stop.sh to keep the data.
#
# Asks for confirmation unless --yes is given. Safe to run multiple times.
#
# Usage: ./scripts/reset.sh [-y|--yes] [-h|--help]

set -Eeuo pipefail

# shellcheck source=SCRIPTDIR/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error ${LINENO}' ERR

ASSUME_YES=0

usage() {
    cat <<EOF
Usage: $(basename "$0") [-y|--yes] [-h|--help]

  Removes containers, network and volume. ALL STUDENT DATA IS DELETED.

  -y, --yes    Do not ask for confirmation
  -h, --help   Show this help
EOF
}

parse_args() {
    while [[ $# -gt 0 ]]; do
        case "$1" in
            -y|--yes)  ASSUME_YES=1 ;;
            -h|--help) usage; exit 0 ;;
            *)         log_error "Unknown option: $1"; usage; exit 2 ;;
        esac
        shift
    done
}

confirm() {
    if [[ ${ASSUME_YES} -eq 1 ]] || ! volume_exists "${VOLUME_NAME}"; then
        return 0
    fi
    log_warn "This deletes volume ${VOLUME_NAME} and all student data in it."
    local answer=""
    read -r -p "Continue? [y/N] " answer || true
    if [[ ! "${answer}" =~ ^[Yy]([Ee][Ss])?$ ]]; then
        log_info "Cancelled, nothing was removed."
        exit 0
    fi
}

main() {
    parse_args "$@"
    load_env
    require_docker
    confirm

    # Containers first: a network or volume in use cannot be removed.
    remove_container "${APP_CONTAINER}"
    remove_container "${DB_CONTAINER}"
    remove_network "${NETWORK_NAME}"
    remove_volume "${VOLUME_NAME}"

    log_ok "SIS reset. Run ./scripts/start.sh for a clean system."
}

main "$@"
