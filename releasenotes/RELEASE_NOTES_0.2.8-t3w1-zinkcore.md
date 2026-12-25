# ZInkCore 0.2.8-t3w1+hybrid · Heltec V3 diagnostic build

The local t3-based test image adds five read-only [uplink queries](../docs/CLI_commands.md#hybrid-uplink-diagnostics)
alongside the existing `get mqtt.status`. Capture all six before rebooting.
Counters and timestamps are volatile. Wi-Fi, DHCP and MQTT recovery policies are unchanged.
The diagnostic option defaults to off in regular builds. Hardware acceptance is pending.
