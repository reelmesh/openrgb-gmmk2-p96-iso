#!/usr/bin/env bash
# flash_gmmk2_openrgb.sh
#
# Backup the current GMMK2 P96 ISO firmware and flash the OpenRGB+Vial build.
# Uses wb32-dfu-updater_cli (official WB32 flasher).
#
# Usage:
#   1. Put keyboard in DFU mode (hold FN + Esc, plug in USB)
#   2. ./flash_gmmk2_openrgb.sh
#
# To restore the backup:
#   ./flash_gmmk2_openrgb.sh --restore <backup-file>

set -euo pipefail

# ---------------------------------------------------------------------------
# Configuration
# ---------------------------------------------------------------------------
NEW_FIRMWARE="/home/carlosm/vial-qmk/gmmk_gmmk2_p96_iso_vial.bin"
BACKUP_DIR="${HOME}/gmmk2_firmware_backups"
TOOL="/home/carlosm/wb32-dfu-updater/bin/Linux_64_Debug/wb32-dfu-updater_cli"
FLASH_ADDR="0x08000000"
BACKUP_SIZE="65536"      # 64 KiB — enough for the ~58 KiB application firmware
# ---------------------------------------------------------------------------

print_help() {
    cat <<EOF
Usage: $0 [OPTIONS]

Options:
  -h, --help              Show this help
  -r, --restore FILE      Restore a previously saved backup
  -f, --firmware FILE     Use a different firmware file (default: ${NEW_FIRMWARE})
  -y, --yes               Skip confirmation prompts

Examples:
  Flash new OpenRGB+Vial firmware:
    $0

  Restore from backup:
    $0 --restore ${BACKUP_DIR}/gmmk2_backup_YYYYMMDD_HHMMSS.bin
EOF
}

# Parse args
RESTORE_FILE=""
SKIP_PROMPT=false

while [[ $# -gt 0 ]]; do
    case "$1" in
        -h|--help)
            print_help
            exit 0
            ;;
        -r|--restore)
            RESTORE_FILE="$2"
            shift 2
            ;;
        -f|--firmware)
            NEW_FIRMWARE="$2"
            shift 2
            ;;
        -y|--yes)
            SKIP_PROMPT=true
            shift
            ;;
        *)
            echo "Unknown option: $1"
            print_help
            exit 1
            ;;
    esac
done

# Sanity checks
check_tool() {
    if [[ ! -x "${TOOL}" ]]; then
        echo "ERROR: wb32-dfu-updater_cli not found at: ${TOOL}"
        echo "Build it with:"
        echo "  cd /home/carlosm/wb32-dfu-updater && ./bootstrap.sh"
        exit 1
    fi
}

check_firmware() {
    if [[ ! -f "${NEW_FIRMWARE}" ]]; then
        echo "ERROR: Firmware file not found: ${NEW_FIRMWARE}"
        echo "Build it first with:"
        echo "  cd /home/carlosm/vial-qmk && qmk compile -kb gmmk/gmmk2/p96/iso -km vial"
        exit 1
    fi
}

# ---------------------------------------------------------------------------
# Wait for DFU device
# ---------------------------------------------------------------------------
wait_for_dfu() {
    echo ""
    echo "Looking for WB32 DFU device..."
    if ! ${TOOL} --list 2>/dev/null | grep -qiE "WB32|DFU|320F"; then
        echo ""
        echo "No WB32 DFU device found."
        echo ""
        echo "Put the keyboard in DFU mode now:"
        echo "  1. Unplug the keyboard"
        echo "  2. Hold FN + Esc"
        echo "  3. Keep holding and plug the keyboard back in"
        echo "  4. Wait 2 seconds, then release FN + Esc"
        echo ""
        if [[ "${SKIP_PROMPT}" != true ]]; then
            read -rp "Press Enter when ready..."
        fi
    else
        echo ""
        echo "DFU device found:"
        ${TOOL} --list
        echo ""
    fi
}

# ---------------------------------------------------------------------------
# Backup current firmware
# ---------------------------------------------------------------------------
do_backup() {
    mkdir -p "${BACKUP_DIR}"
    local timestamp
    timestamp=$(date +%Y%m%d_%H%M%S)
    local backup_file="${BACKUP_DIR}/gmmk2_backup_${timestamp}.bin"

    echo "Backing up current firmware to: ${backup_file}"
    ${TOOL} -w -U "${backup_file}" -s "${FLASH_ADDR}" -Z "${BACKUP_SIZE}"

    local size
    size=$(stat -c%s "${backup_file}")
    echo "Backup complete: ${size} bytes"
    echo ""
    echo "If anything goes wrong, restore with:"
    echo "  $0 --restore ${backup_file}"
    echo ""
}

# ---------------------------------------------------------------------------
# Flash firmware
# ---------------------------------------------------------------------------
do_flash() {
    local firmware="$1"
    echo "Flashing: ${firmware}"
    ${TOOL} -w -D "${firmware}" -s "${FLASH_ADDR}"
    echo "Flash complete. The keyboard should reset automatically."
}

# ---------------------------------------------------------------------------
# Main
# ---------------------------------------------------------------------------
main() {
    check_tool

    if [[ -n "${RESTORE_FILE}" ]]; then
        if [[ ! -f "${RESTORE_FILE}" ]]; then
            echo "ERROR: Restore file not found: ${RESTORE_FILE}"
            exit 1
        fi

        echo ""
        echo "=========================================================="
        echo " RESTORE MODE"
        echo " This will overwrite the current firmware with:"
        echo "   ${RESTORE_FILE}"
        echo "=========================================================="
        echo ""

        if [[ "${SKIP_PROMPT}" != true ]]; then
            read -rp "Are you sure? Type 'yes' to continue: " confirm
            if [[ "${confirm}" != "yes" ]]; then
                echo "Aborted."
                exit 0
            fi
        fi

        wait_for_dfu
        do_flash "${RESTORE_FILE}"
        exit 0
    fi

    check_firmware

    echo ""
    echo "=========================================================="
    echo " FLASH GMMK2 P96 ISO with OpenRGB+Vial"
    echo " Firmware: ${NEW_FIRMWARE}"
    echo " Flash address: ${FLASH_ADDR}"
    echo "=========================================================="
    echo ""

    if [[ "${SKIP_PROMPT}" != true ]]; then
        read -rp "Are you sure? Type 'yes' to continue: " confirm
        if [[ "${confirm}" != "yes" ]]; then
            echo "Aborted."
            exit 0
        fi
    fi

    wait_for_dfu
    do_backup
    wait_for_dfu
    do_flash "${NEW_FIRMWARE}"

    echo ""
    echo "Done. Unplug and replug the keyboard if it did not reset automatically."
    echo "Then test with:"
    echo "  sudo python3 /home/carlosm/Documents/Dev/OpenRGB+Support/openrgb_gmmk2_test.py"
}

main "$@"
