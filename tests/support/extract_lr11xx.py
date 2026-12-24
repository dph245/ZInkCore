"""Extract the LR11xx RX path for the host fake bus."""
import re
import sys
from pathlib import Path

source = Path(sys.argv[1]).read_text()
names = """
standby rx_header_lacks_crc rx_enter_standby dc_arm dc_restore dc_fault rx_duty_cycle_start irq_get
dc_rx_in_flight rssi_settle_us rssi_settle rssi_begin rssi_end get_rssi_burst
get_rssi_inst rx_read rx_read_diag last_rx_crc stop sleep recover wedge_watchdog_handler
"""
with Path(sys.argv[2]).open("w") as out:
    functions = {}
    for name in names.split():
        match = re.search(r"^(?:static |int16_t |int |bool )[^\n]*?\blr11xx_" + name +
                          r"\([^;{]+\)\n\{.*?^\}", source, re.M | re.S)
        if not match:
            raise ValueError(f"Cannot extract lr11xx_{name}")
        functions[name] = match.group()
        print(match.group(), file=out)

    hal = Path(sys.argv[3]).read_text()
    for line in hal.splitlines():
        if line.startswith("#define LR11XX_") and "_TIMEOUT_MS " in line:
            print(line, file=out)
    wait = re.search(r"^static lr11xx_hal_status_t wait_on_busy\(.*?^\}", hal, re.M | re.S)
    if not wait:
        raise ValueError("Cannot extract wait_on_busy")
    print(wait.group(), file=out)

    for line in hal.splitlines():
        if line.startswith(("#define LR11XX_STAT1_CMD_STATUS", "#define LR11XX_CMD_STATUS_DATA",
                            "#define LR11XX_READ_ATTEMPTS")):
            print(line, file=out)
    read = re.search(r"^lr11xx_hal_status_t lr11xx_hal_read\(.*?^\}", hal, re.M | re.S)
    if not read:
        raise ValueError("Cannot extract lr11xx_hal_read")
    print(read.group(), file=out)

    # Exercise the identical receive path without instrumentation on the same fake bus.
    baseline = ["hal_read", "rx_header_lacks_crc", "irq_get", "rx_read"]
    functions["hal_read"] = read.group()
    print("#undef CONFIG_LORA_LR11XX_RX_DIAG_CRC32", file=out)
    print("#undef CONFIG_LORA_LR11XX_RX_DIAG", file=out)
    for name in baseline:
        print(f"#define lr11xx_{name} plain_{name}", file=out)
    for name in baseline:
        print(functions[name], file=out)
    for name in baseline:
        print(f"#undef lr11xx_{name}", file=out)
