"""Compile the CLI, queue consumer and SX126x LoRa status branch with host fakes."""
import re
import sys
from pathlib import Path

companion, cli, radio, patch, output = map(Path, sys.argv[1:])
with output.open("w") as out:
    for source, signature in [(cli, "bool CommonCLI::handleRssiCmd"),
                              (radio, "int LoRaRadio::recvRaw"),
                              (radio, "void LoRaRadio::rxCallbackStatic"),
                              (companion, "void CompanionMesh::sendPush"),
                              (companion, "bool CompanionMesh::writeFrame"),
                              (companion, "void CompanionMesh::logRxRaw")]:
        match = re.search("^" + signature + r"\(.*?^\}", source.read_text(), re.M | re.S)
        if not match:
            raise ValueError(f"Missing {signature}")
        print(match.group(), file=out)

    # Patch 0003 includes the LoRa branch but starts inside the GFSK branch.
    text = patch.read_text().split("@@ static int sx126x_get_packet_status(", 1)[1].split("\n@@", 1)[0]
    lines = [line[1:] for line in text.splitlines() if line.startswith((" ", "+"))]
    start = next(i for i, line in enumerate(lines) if line.startswith("\tret = sx126x_hal_read_cmd("))
    print("static int sxStatus(Chip *data, int16_t *rssi, int8_t *snr) {", file=out)
    print("    uint8_t buf[3]; int ret;", file=out)
    print("\n".join(lines[start:]), file=out)
    print("}", file=out)
