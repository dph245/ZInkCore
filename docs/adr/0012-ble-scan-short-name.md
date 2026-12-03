# ADR 0012 — Optional BLE scan suffix

Status: accepted (2026-11-29)

## Context

The scan response has room for ten characters after `MeshCore-ZInkCore-`.
Mesh node names with the same first ten characters can therefore appear
identical when scanning for Companions.

## Decision

The Companion CLI configures an optional suffix in `prefs.json` under
`zc.ble_name`. USB, the app CLI and contacts with remote CLI permission
use the same setting. The BLE adapter loads it at boot and uses it in the scan
response. The GAP name and the MeshCore protocols continue to use the node
name. Existing Bluetooth identity addressing follows ADR 0004.

## Consequences

An empty suffix restores the existing node-name derivation. Existing settings
files use this default. The legacy binary preference layout is unchanged.
