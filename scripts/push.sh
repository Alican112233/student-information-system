#!/usr/bin/env bash
# push.sh - Pushes the application image to Docker Hub.
# Pushes two tags: the version tag (APP_VERSION or the argument) and "latest".
#
# Prerequisite: docker login  (with the Docker Hub account opened with your school email)
#
# Usage: ./scripts/push.sh [version]      e.g. ./scripts/push.sh v0.2

set -Eeuo pipefail

# shellcheck source=SCRIPTDIR/common.sh
source "$(dirname "${BASH_SOURCE[0]}")/common.sh"

trap 'on_error ${LINENO}' ERR

if [[ "${1:-}" == "-h" || "${1:-}" == "--help" ]]; then
    echo "Usage: $(basename "$0") [version]   - push <APP_IMAGE>:<version> and :latest to Docker Hub"
    exit 0
fi

main() {
    load_env
    require_docker

    local version="${1:-${APP_VERSION}}"

    if [[ "${APP_IMAGE}" == your-dockerhub-username/* ]]; then
        log_error "APP_IMAGE is still the placeholder. Set APP_IMAGE=<dockerhub-user>/sis-project-app in .env"
        exit 1
    fi

    if ! [[ "${version}" =~ ^v[0-9]+\.[0-9]+(\.[0-9]+)?$ ]]; then
        log_error "Version '${version}' is not semantic (expected e.g. v0.2 or v1.0.0)."
        exit 1
    fi

    if ! docker image inspect "${APP_IMAGE}:${version}" >/dev/null 2>&1; then
        log_info "Image ${APP_IMAGE}:${version} not found locally, building it..."
        docker build -t "${APP_IMAGE}:${version}" -t "${APP_IMAGE}:latest" "${PROJECT_ROOT}"
    fi
    # Make sure :latest points to the version being pushed.
    docker tag "${APP_IMAGE}:${version}" "${APP_IMAGE}:latest"

    local tag
    for tag in "${version}" latest; do
        log_info "Pushing ${APP_IMAGE}:${tag}..."
        if ! docker push "${APP_IMAGE}:${tag}"; then
            log_error "Push failed. Are you logged in? Run: docker login"
            exit 1
        fi
        log_ok "Pushed ${APP_IMAGE}:${tag}"
    done

    log_ok "Done: https://hub.docker.com/r/${APP_IMAGE}"
}

main "$@"
