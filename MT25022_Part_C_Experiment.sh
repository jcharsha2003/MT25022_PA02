#!/usr/bin/env bash
# MT25022
#
# =====================================================================================
#
# Filename:  MT25022_Part_C_Experiment.sh
#
# Description: Automated experiment runner for PA02 Part C.
#
# =====================================================================================

set -euo pipefail

# Project root directory
ROOT_DIR="/home/iiitd/Desktop/chandu/MT25022_PA02"

# Experiment parameters
MESSAGE_SIZES=(64 256 1024 4096)
THREAD_COUNTS=(1 2 4 8)
DURATION_SEC=5

# Network namespace configuration
NS_SERVER="ns_server"
NS_CLIENT="ns_client"
VETH_SERVER="veth_server"
VETH_CLIENT="veth_client"
SERVER_IP="10.0.0.1"
CLIENT_IP="10.0.0.2"

# Ports
PORT_A1=9000
PORT_A2=9001
PORT_A3=9002

COMBINED_CSV="${ROOT_DIR}/MT25022_Part_C_results.csv"
PERF_EVENTS="cycles,context-switches,cache-misses,L1-dcache-load-misses,LLC-load-misses"

setup_namespaces() {
    echo "Setting up network namespaces..."
    cleanup_namespaces 2>/dev/null || true
    ip netns add "${NS_SERVER}"
    ip netns add "${NS_CLIENT}"
    ip link add "${VETH_SERVER}" type veth peer name "${VETH_CLIENT}"
    ip link set "${VETH_SERVER}" netns "${NS_SERVER}"
    ip link set "${VETH_CLIENT}" netns "${NS_CLIENT}"
    ip netns exec "${NS_SERVER}" ip addr add "${SERVER_IP}/24" dev "${VETH_SERVER}"
    ip netns exec "${NS_SERVER}" ip link set "${VETH_SERVER}" up
    ip netns exec "${NS_SERVER}" ip link set lo up
    ip netns exec "${NS_CLIENT}" ip addr add "${CLIENT_IP}/24" dev "${VETH_CLIENT}"
    ip netns exec "${NS_CLIENT}" ip link set "${VETH_CLIENT}" up
    ip netns exec "${NS_CLIENT}" ip link set lo up
}

cleanup_namespaces() {
    ip netns del "${NS_SERVER}" 2>/dev/null || true
    ip netns del "${NS_CLIENT}" 2>/dev/null || true
    ip link del "${VETH_SERVER}" 2>/dev/null || true
}

check_root() {
    if [[ $EUID -ne 0 ]]; then
        echo "Warning: Not running as root. Falling back to localhost mode."
        USE_NAMESPACES=0
        SERVER_IP="127.0.0.1"
    else
        USE_NAMESPACES=1
    fi
}

check_perf() {
    if ! command -v perf >/dev/null 2>&1; then
        echo "Warning: perf not found."
        PERF_AVAILABLE=0
    else
        PERF_AVAILABLE=1
    fi
}

start_server() {
    local impl="$1" port="$2" bin="$3"
    local log="${ROOT_DIR}/MT25022_Part_C_server_${impl}.log"
    if [[ ${USE_NAMESPACES} -eq 1 ]]; then
        ip netns exec "${NS_SERVER}" "${ROOT_DIR}/${bin}" "${port}" >"${log}" 2>&1 &
    else
        "${ROOT_DIR}/${bin}" "${port}" >"${log}" 2>&1 &
    fi
    local pid=$!
    sleep 1
    echo "${pid}"
}

stop_server() {
    local pid="$1"
    kill "${pid}" 2>/dev/null || true
    wait "${pid}" 2>/dev/null || true
}

run_client() {
    local bin="$1" msg="$2" thr="$3" log="$4" plog="$5" port="$6"
    local cmd
    if [[ ${USE_NAMESPACES} -eq 1 ]]; then
        cmd="ip netns exec ${NS_CLIENT} ${ROOT_DIR}/${bin} ${SERVER_IP} ${port} ${msg} ${thr} ${DURATION_SEC}"
    else
        cmd="${ROOT_DIR}/${bin} ${SERVER_IP} ${port} ${msg} ${thr} ${DURATION_SEC}"
    fi
    
    if [[ ${PERF_AVAILABLE} -eq 1 ]]; then
        perf stat -x, -e "${PERF_EVENTS}" -o "${plog}" -- ${cmd} >"${log}" 2>&1 || true
        if [[ ! -s "${log}" ]] || ! grep -q "SUMMARY" "${log}"; then
            ${cmd} >"${log}" 2>&1 || true
        fi
    else
        ${cmd} >"${log}" 2>&1 || true
    fi
}

summary_value() {
    local line="$1" key="$2"
    echo "${line}" | awk -v k="${key}" '{for(i=1;i<=NF;i++){split($i,a,"="); if(a[1]==k){print a[2]; exit}}}'
}

perf_value() {
    local file="$1" ev="$2"
    # Matches if $3 contains the event name (regex) and $1 is numeric
    # Sums values across PMUs (e.g. cpu_core/cycles/ and cpu_atom/cycles/)
    awk -F',' -v ev="${ev}" 'tolower($3) ~ tolower(ev) && $1 ~ /^[0-9]+$/ {v+=$1} END {if(v=="") print "NA"; else print v}' "${file}" || echo "NA"
}

cd "${ROOT_DIR}"
check_root
check_perf

rm -f "${COMBINED_CSV}"
printf "impl,msg_size,threads,duration_sec,total_bytes,total_msgs,throughput_gbps,avg_latency_us,cycles,context_switches,cache_misses,l1_dcache_load_misses,llc_load_misses\n" > "${COMBINED_CSV}"

make silent

if [[ ${USE_NAMESPACES} -eq 1 ]]; then
    setup_namespaces
    trap cleanup_namespaces EXIT
fi

for impl in A1 A2 A3; do
    case "${impl}" in
        A1) SBIN="MT25022_Part_A1_Server"; CBIN="MT25022_Part_A1_Client"; PORT="${PORT_A1}";;
        A2) SBIN="MT25022_Part_A2_Server"; CBIN="MT25022_Part_A2_Client"; PORT="${PORT_A2}";;
        A3) SBIN="MT25022_Part_A3_Server"; CBIN="MT25022_Part_A3_Client"; PORT="${PORT_A3}";;
    esac
    
    SPID=$(start_server "${impl}" "${PORT}" "${SBIN}")
    
    for msg in "${MESSAGE_SIZES[@]}"; do
        for thr in "${THREAD_COUNTS[@]}"; do
            echo "Running ${impl} msg=${msg} thr=${thr}"
            LOG="${ROOT_DIR}/tmp.log"
            # Encode experiment parameters in the perf log filename
            PLOG="${ROOT_DIR}/${impl}_${msg}B_${thr}T_perf.txt"
            run_client "${CBIN}" "${msg}" "${thr}" "${LOG}" "${PLOG}" "${PORT}"
            
            SLINE=$(grep '^SUMMARY ' "${LOG}" || true)
            if [[ -n "${SLINE}" ]]; then
                TB=$(summary_value "${SLINE}" "total_bytes")
                TM=$(summary_value "${SLINE}" "total_msgs")
                DS=$(summary_value "${SLINE}" "duration_sec")
                TP=$(summary_value "${SLINE}" "throughput_gbps")
                AL=$(summary_value "${SLINE}" "avg_latency_us")
                
                CY="NA"; CT="NA"; CM="NA"; L1="NA"; LL="NA"
                if [[ -s "${PLOG}" ]]; then
                    CY=$(perf_value "${PLOG}" "cycles")
                    CT=$(perf_value "${PLOG}" "context-switches")
                    CM=$(perf_value "${PLOG}" "cache-misses")
                    L1=$(perf_value "${PLOG}" "L1-dcache-load-misses")
                    LL=$(perf_value "${PLOG}" "LLC-load-misses")
                fi
                printf "%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s,%s\n" "${impl}" "${msg}" "${thr}" "${DS}" "${TB}" "${TM}" "${TP}" "${AL}" "${CY}" "${CT}" "${CM}" "${L1}" "${LL}" >> "${COMBINED_CSV}"
            fi
            rm -f "${LOG}" 
        done
    done
    stop_server "${SPID}"
done

echo "Experiments completed."
# Use the virtual environment's Python interpreter if available to avoid ModuleNotFoundError
if [[ -x "${ROOT_DIR}/.venv/bin/python3" ]]; then
    "${ROOT_DIR}/.venv/bin/python3" "${ROOT_DIR}/MT25022_Part_D_Plotting.py" || true
else
    python3 "${ROOT_DIR}/MT25022_Part_D_Plotting.py" || true
fi
echo "All done."
