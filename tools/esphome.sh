#!/usr/bin/env bash
# Uruchamia ESPHome w JEDNORAZOWYM kontenerze (docker run --rm), zamontowanym tylko na katalog projektu.
# Nie dotyka działającego kontenera 'esphome' ani HA. Przykład: ./tools/esphome.sh config e1003-panel.yaml
set -euo pipefail
cd "$(dirname "$0")/.."
IMG="${ESPHOME_IMAGE:-esphome/esphome:2026.8.2}"
# ESPHOME_DOCKER_ARGS - dodatkowe argumenty docker, np. przekazanie portu USB: ESPHOME_DOCKER_ARGS="--device=/dev/ttyACM0"
# shellcheck disable=SC2086
exec docker run --rm ${ESPHOME_DOCKER_ARGS:-} -v "$PWD:/config" -e ESPHOME_DATA_DIR=/config/.esphome "$IMG" "$@"
