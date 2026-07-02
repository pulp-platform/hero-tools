#! /usr/bin/env bash
# Copyright 2025 ETH Zurich and University of Bologna.
# Solderpad Hardware License, Version 0.51, see LICENSE for details.
# SPDX-License-Identifier: SHL-0.51

# Paul Scheffler <paulsc@iis.ee.ethz.ch>

SCNAME="$(basename -- "${0}")"
DEFAULT_HOST="weissenstein"
DEFAULT_SSH="${DEFAULT_HOST}"
DEFAULT_TIMEOUT=300
DEFAULT_LEASE=1h
DEFAULT_BAUD=115200


do_book() {
    PARAM_FILE="${2}"
    FPGA_CLASS="${3:-genesys2}"
    FPGA_SSH="${4:-${DEFAULT_SSH}}"

    # Book an available FPGA, getting its name
    if FPGA_BOOKING="$(ssh "${FPGA_SSH}" -x "fpga book --class ${FPGA_CLASS}")"; then
        FPGA_BOOKED=$(echo "$FPGA_BOOKING" | cut -d ' ' -f 3)
        echo "[${SCNAME}] Booked FPGA ${FPGA_BOOKED}"
    else
        echo "[${SCNAME}] Error: failed to book FPGA of class ${FPGA_CLASS}" >&2
        exit 1
    fi

    # Start a hardware server and get key variables (Lines 2 to 5, strip control codes, get only what we need):
    # -- FPGA_PARAMS[0]: TCP port
    # -- FPGA_PARAMS[1]: Xilinx GDB port
    # -- FPGA_PARAMS[2]: Xilinx JTAG serial number
    # -- FPGA_PARAMS[3]: OpenOCD GDB port
    if FPGA_ROUT="$(ssh "${FPGA_SSH}" -tt -o LogLevel=QUIET "source /etc/profile; fpga run -b ${FPGA_BOOKED}")"; then
        FPGA_ROUT=$(echo "${FPGA_ROUT}" | sed -n "2,5p" | sed "s,\x1B\[[0-9;]*[a-zA-Z],,g" | cut -d ":" -f 3 | tr -s '[:space:]' ' ')
        IFS='  ' read -r -a FPGA_PARAMS <<< "${FPGA_ROUT}"
        echo "[${SCNAME}] Started hwserver with parameters: ${FPGA_PARAMS[*]}"
    else
        echo "[${SCNAME}] Error: cannot start hwserver for ${FPGA_BOOKED}" >&2
        exit 2
    fi

    # Get machine-readable info on FPGA
    if ! FPGA_INFO="$(ssh "${FPGA_SSH}" "fpga list -em | grep ${FPGA_BOOKED}")"; then
        echo "[${SCNAME}] Error: cannot find FPGA info on ${FPGA_BOOKED}" >&2
        exit 3
    fi

    # Get list of possible USB TTYs from FPGA info, then intended UART
    # TODO: What is the exact logic behind this?
    FPGA_UART=""
    FPGA_UARTS="$(echo "${FPGA_INFO}" | tr "," "\n" | grep "/dev/ttyUSB" | tr "|" "\n" | grep "/dev/ttyUSB" | tr "\n" " ")";
    for dev in $FPGA_UARTS; do
        SYMLINKS=$(ssh "${FPGA_SSH}" "udevadm info -n ${dev} -q symlink")
        case "$FPGA_CLASS" in
            genesys2)
                if echo "$SYMLINKS" | grep -qE 'usb-FTDI_FT232R_USB_UART_[[:alnum:]]+-if00-port0'; then
                    FPGA_UART=$dev
                    break
                fi
                ;;
            vcu128)
                if echo "$SYMLINKS" | grep -qE 'usb-Xilinx_VCU128_[[:alnum:]]+-if01-port0'; then
                    FPGA_UART=$dev
                    break
                fi
                ;;
            vcu118)
                if echo "$SYMLINKS" | grep -qE 'usb-Silicon_Labs_CP2105_Dual_USB_to_UART_Bridge_Controller_[[:alnum:]]+-if01-port0'; then
                    FPGA_UART=$dev
                    break
                fi
                ;;
        esac
    done

    # Report on UART
    if [ -z "${FPGA_UART}" ]; then
        echo "[${SCNAME}] Error: cannot find suitable UART for ${FPGA_BOOKED}" >&2
        exit 4
    else
        echo "[${SCNAME}] Found suitable UART ${FPGA_UART}"
    fi

    # Write parameter file
    echo "${FPGA_CLASS} ${FPGA_BOOKED} ${FPGA_PARAMS[0]} ${FPGA_PARAMS[2]} ${FPGA_UART}" > ${PARAM_FILE}
}


do_makevars() {
    PARAM_FILE="${2}"
    FPGA_HOST="${3:-${DEFAULT_HOST}}"

    read -r -a PARAMS < ${PARAM_FILE}

    # TODO: Remove wildcard hack for missing last hexit in FPGA serial number
    echo "export XILINX_BOARD=${PARAMS[0]}"
    echo "export XILINX_BOARD_NAME=${PARAMS[1]}"
    echo "export XILINX_HOST=${FPGA_HOST}"
    echo "export XILINX_PORT=${PARAMS[2]}"
}


do_starttty() {
    PARAM_FILE="${2}"
    SCR_NAME="${3}"
    TTY_BAUD="${6:-${DEFAULT_BAUD}}"
    FPGA_SSH="${7:-${DEFAULT_SSH}}"

    read -r -a PARAMS < ${PARAM_FILE}

    # Spawn screen and set fast log flush (every half second)
    if ! ssh "${FPGA_SSH}" "rm -rf ${PARAM_FILE}.log; screen -dmS ${SCR_NAME} -L -Logfile ${PARAM_FILE}.log ${PARAMS[4]} ${TTY_BAUD}; screen -XS ${SCR_NAME} logfile flush 0.5"; then
        echo "[${SCNAME}] Error: Spawning UART screen failed with name ${SCR_NAME}" >&2
        exit 5
    fi
}


do_watchtty() {
    PARAM_FILE="${2}"
    SCR_NAME="${3}"
    MATCH_STR="${4}"
    TIMEOUT="${5:-${DEFAULT_TIMEOUT}}"
    FPGA_SSH="${7:-${DEFAULT_SSH}}"

    read -r -a PARAMS < ${PARAM_FILE}

    # Scan log file with AWK until desired string found
    if ssh "${FPGA_SSH}" "timeout ${TIMEOUT} tail -f -n +1 -s 0.1 ${PARAM_FILE}.log" | awk "BEGIN { found=1 } { print } /${MATCH_STR}/ { found=0; exit } END { exit found }"; then
        echo "[${SCNAME}] Found matching expression in UART"
    else
        echo "[${SCNAME}] Error: UART watch failed with timeout ${TIMEOUT}" >&2
        exit 6
    fi

    # Quit screen
    # Scan log file with AWK until desired string found
    if ! ssh "${FPGA_SSH}" "screen -XS ${SCR_NAME} quit" ; then
        echo "[${SCNAME}] Error: Failed to quit screen with name ${SCR_NAME}" >&2
        exit 7
    fi
}


do_release() {
    PARAM_FILE="${2}"
    FPGA_SSH="${3:-${DEFAULT_SSH}}"

    read -r -a PARAMS < ${PARAM_FILE}

    if ssh "${FPGA_SSH}" "fpga release -b ${PARAMS[1]}"; then
        echo "[${SCNAME}] Released FPGA ${PARAMS[1]}"
        rm -f ${PARAM_FILE} ${PARAM_FILE}.log
    else
        echo "[${SCNAME}] Error: Cannot release FPGA ${PARAMS[1]}" >&2
        exit 8
    fi
}


case "${1}" in
    book)
        do_book "$@" ;;
    makevars)
        do_makevars "$@" ;;
    starttty)
        do_starttty "$@" ;;
    watchtty)
        do_watchtty "$@" ;;
    release)
        do_release "$@" ;;
    *)
        echo "[${SCNAME}] Error : Usage ${SCNAME} {book|makevars|starttty|watchtty|release}" >&2
        exit 9 ;;
esac
