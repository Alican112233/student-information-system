#!/usr/bin/env bash
# common.sh - Shared helpers for SIS orchestration scripts.
# This file is sourced by start.sh, stop.sh, status.sh, reset.sh and push.sh.
# It is not meant to be executed directly.

# Resolve the project root (one level above scripts/).
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_ROOT="$(cd "${SCRIPT_DIR}/.." && pwd)"
export PROJECT_ROOT

# ---------- logging ----------
log_info()  { printf '\033[0;34m[INFO]\033[0m  %s\n' "$*"; }
log_ok()    { printf '\033[0;32m[ OK ]\033[0m  %s\n' "$*"; }
log_warn()  { printf '\033[0;33m[WARN]\033[0m  %s\n' "$*" >&2; }
log_error() { printf '\033[0;31m[FAIL]\033[0m  %s\n' "$*" >&2; }

# Called by the ERR trap in each script. The scripts use "set -E" so the trap
# also fires for commands that fail inside functions.
on_error() {
    local exit_code=$?
    local line_no=${1:-unknown}
    # BASH_SOURCE[1] is the file the failing line is in (a script or common.sh).
    local source_file="${BASH_SOURCE[1]:-$0}"
    log_error "$(basename "$0") failed at ${source_file##*/}:${line_no} (exit code ${exit_code})."
    exit "${exit_code}"
}

# ---------- environment ----------
# Loads .env if present, otherwise falls back to .env.example, then applies
# defaults for anything still unset.
load_env() {
    local env_file="${PROJECT_ROOT}/.env"
    if [[ ! -f "${env_file}" ]]; then
        env_file="${PROJECT_ROOT}/.env.example"
        log_warn ".env not found, using .env.example (copy it: cp .env.example .env)"
    fi
    if [[ -f "${env_file}" ]]; then
        # Read KEY=VALUE lines. Variables already set in the shell win over the
        # file, so one-off overrides work:  APP_VERSION=v1.0 ./scripts/push.sh
        local line key value
        while IFS= read -r line || [[ -n "${line}" ]]; do
            line="${line%$'\r'}"                       # tolerate Windows line endings
            [[ -z "${line}" || "${line}" == \#* ]] && continue
            [[ "${line}" != *=* ]] && continue
            key="${line%%=*}"
            value="${line#*=}"
            key="${key//[[:space:]]/}"
            [[ "${key}" =~ ^[A-Za-z_][A-Za-z0-9_]*$ ]] || continue
            # strip one pair of surrounding quotes
            if [[ "${value}" =~ ^\"(.*)\"$ || "${value}" =~ ^\'(.*)\'$ ]]; then
                value="${BASH_REMATCH[1]}"
            fi
            if [[ -z "${!key+x}" ]]; then
                export "${key}=${value}"
            fi
        done < "${env_file}"
    fi

    : "${NETWORK_NAME:=sis-net}"
    : "${VOLUME_NAME:=sis-pgdata}"
    : "${DB_CONTAINER:=sis-db}"
    : "${APP_CONTAINER:=sis-app}"
    : "${POSTGRES_IMAGE:=postgres:latest}"
    : "${POSTGRES_USER:=sis_user}"
    : "${POSTGRES_PASSWORD:=change_me}"
    : "${POSTGRES_DB:=sis_db}"
    : "${DB_PORT:=5432}"
    : "${DB_HOST_PORT:=}"
    : "${APP_IMAGE:=your-dockerhub-username/sis-project-app}"
    : "${APP_VERSION:=v1.0}"
    : "${DB_READY_TIMEOUT:=60}"
}

# ---------- prerequisites ----------
require_docker() {
    if ! command -v docker >/dev/null 2>&1; then
        log_error "docker command not found. Install Docker first (see INSTALL.md)."
        exit 1
    fi
    if ! docker info >/dev/null 2>&1; then
        log_error "Docker daemon is not reachable. Is Docker running? (sudo service docker start)"
        exit 1
    fi
}

# ---------- docker state helpers ----------
network_exists()   { docker network inspect "$1" >/dev/null 2>&1; }
volume_exists()    { docker volume inspect "$1" >/dev/null 2>&1; }
container_exists() { docker container inspect "$1" >/dev/null 2>&1; }

container_running() {
    [[ "$(docker container inspect -f '{{.State.Running}}' "$1" 2>/dev/null)" == "true" ]]
}

# Stops and removes a container if it exists. Safe to call repeatedly.
remove_container() {
    local name="$1"
    if container_exists "${name}"; then
        log_info "Removing container ${name}..."
        docker rm -f "${name}" >/dev/null
        log_ok "Container ${name} removed."
    else
        log_info "Container ${name} does not exist, skipping."
    fi
}

# Removes a network if it exists. Safe to call repeatedly.
remove_network() {
    local name="$1"
    if network_exists "${name}"; then
        log_info "Removing network ${name}..."
        docker network rm "${name}" >/dev/null
        log_ok "Network ${name} removed."
    else
        log_info "Network ${name} does not exist, skipping."
    fi
}

# Removes a volume (and the data in it) if it exists. Safe to call repeatedly.
remove_volume() {
    local name="$1"
    if volume_exists "${name}"; then
        log_info "Removing volume ${name}..."
        docker volume rm "${name}" >/dev/null
        log_ok "Volume ${name} removed."
    else
        log_info "Volume ${name} does not exist, skipping."
    fi
}
