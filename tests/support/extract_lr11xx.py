"""Extract the LR11xx RX path for the host fake bus."""
import re
import sys
from pathlib import Path

source = Path(sys.argv[1]).read_text()
names = """
standby rx_enter_standby dc_arm dc_restore dc_fault rx_duty_cycle_start irq_get
dc_rx_in_flight rssi_settle_us rssi_settle rssi_begin rssi_end get_rssi_burst
get_rssi_inst rx_read stop sleep recover wedge_watchdog_handler
"""
with Path(sys.argv[2]).open("w") as out:
    for name in names.split():
        match = re.search(r"^(?:static |int16_t |int )[^\n]*?\blr11xx_" + name +
                          r"\([^;{]+\)\n\{.*?^\}", source, re.M | re.S)
        if not match:
            raise ValueError(f"Cannot extract lr11xx_{name}")
        print(match.group(), file=out)

    hal = Path(sys.argv[3]).read_text()
    for line in hal.splitlines():
        if line.startswith("#define LR11XX_") and "_TIMEOUT_MS " in line:
            print(line, file=out)
    wait = re.search(r"^static lr11xx_hal_status_t wait_on_busy\(.*?^\}", hal, re.M | re.S)
    if not wait:
        raise ValueError("Cannot extract wait_on_busy")
    print(wait.group(), file=out)
