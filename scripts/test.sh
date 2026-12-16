#!/usr/bin/env bash
# test.sh - Builds the test image and runs the unit + integration tests.
#
# If the SIS database container is running (./scripts/start.sh), the test
# container joins the same private network and the integration tests run
# against PostgreSQL. Otherwise only the unit tests run (integration tests
# are reported as skipped).
#
# The integration tests only use student IDs 990001-990099 and delete them
# afterwards, so real data in the database is not touched.
#
# Usage: ./scripts/test.sh [-h|--help]

set -Eeuo pipefail

# shellcheck source=SCRIPTDIR/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error ${LINENO}' ERR

TEST_IMAGE="sis-project-tests:local"

if [[ "${1:-}" == "-h" || "${1:-}" == "--help" ]]; then
    sed -n '2,12p' "$0" | sed 's/^# \{0,1\}//'
    exit 0
fi

main() {
    load_env
    require_docker

    log_info "Building test image ${TEST_IMAGE} (Dockerfile target: test)..."
    docker build --target test -t "${TEST_IMAGE}" "${PROJECT_ROOT}"
    log_ok "Test image built."

    local -a run_args=(--rm)
    if container_running "${DB_CONTAINER}" && network_exists "${NETWORK_NAME}"; then
        log_info "Database ${DB_CONTAINER} is running: unit + integration tests."
        run_args+=(
            --network "${NETWORK_NAME}"
            -e DB_HOST="${DB_CONTAINER}"
            -e DB_PORT="${DB_PORT}"
            -e DB_NAME="${POSTGRES_DB}"
            -e DB_USER="${POSTGRES_USER}"
            -e DB_PASSWORD="${POSTGRES_PASSWORD}"
        )
    else
        log_warn "Database is not running: only unit tests (start it with ./scripts/start.sh)."
    fi

    if docker run "${run_args[@]}" "${TEST_IMAGE}"; then
        log_ok "All tests passed."
    else
        log_error "Some tests failed."
        exit 1
    fi
}

main "$@"
