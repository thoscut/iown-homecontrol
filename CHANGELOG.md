# Changelog

Changes that affect people who use the library or the ESPHome component. The
detailed engineering record, with every finding and its reasoning, is in
[PRODUCTION_READINESS.md](PRODUCTION_READINESS.md) (entries V1 onwards).

## Unreleased

### Changed - check your configuration

- **Every ESPHome cover needs a `target_address`.** A cover without one used to
  fall back to `0x00003F`, the broadcast address, and moved every paired
  product. Broadcast still works when you write it out, with a warning.
- **A `system_key` switches authenticated sending on.** Before, you also needed
  `encryption_enabled: true`; without it, paired actuators ignored every
  command without a trace. Set `encryption_enabled: false` to keep plain frames.

### Added

- `mac_errors` and `replay_errors` diagnostic sensors.
- [Getting started](docs/GETTING-STARTED.md): from an empty board to a moving
  window.
- [Automating windows and blinds safely](docs/SAFE-AUTOMATION.md).
- The ESPHome configuration log says "Authentication" instead of "Encryption":
  io-homecontrol signs frames but does not encrypt them.

### Fixed

- Velux automation examples use valid Home Assistant syntax.
- The Velux README stated the wrong licence (the project is CC0 1.0).

## 0.7.0

The state before this changelog was started. See
[PRODUCTION_READINESS.md](PRODUCTION_READINESS.md) for its history.
