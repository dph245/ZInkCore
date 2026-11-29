# ZInkCore 0.2.2

BLE Companions can set an independent scan suffix with `set ble.name <shortname>`.
The short name is saved separately from the mesh node name and takes effect
after reboot. Use `get ble.name` to check the saved setting and
`set ble.name default` to restore the scan name derived from the mesh node name.
