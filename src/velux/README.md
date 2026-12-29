# Velux-Specific Support for io-homecontrol

Helpers for driving Velux roof windows (Dachfenster), blinds and shutters over
io-homecontrol: frame builders, model categories, preset positions and rain
sensor parsing. The open/close/position path is confirmed on a real actuator;
see [PRODUCTION_READINESS.md](../../PRODUCTION_READINESS.md) for what is not.

> [!IMPORTANT]
> A window that moves on its own can trap fingers or stay open in a storm.
> Read [Automating windows and blinds safely](../../docs/SAFE-AUTOMATION.md)
> before you automate one.

## Features

### 🪟 Roof Windows (Dachfenster)

- **Ventilation presets** (Lüftungsstellungen)
  - Position 1: 10%, Position 2: 20%, Position 3: 30% - a convention of this
    library, not a Velux specification
  - The window's own "secured ventilation" position (`ventilate()`, Main
    Parameter 0xD803)
  - A simple temperature-to-preset helper (`get_recommended_ventilation()`)

- **Rain sensor frames**
  - Recognises the Execute a Velux rain sensor sends (originator 0x02)
  - Builds a close command that names the rain sensor as its originator

- **Supported Models**
  - GGL / GGU - Top-operated windows
  - GPL / GPU - Top-operated windows
  - GGL/GGU Solar - Solar powered
  - GGL/GGU Electric (KMX 100/200) - Electric motors

### 🎨 Blinds and Shutters

- **Interior Blinds**
  - DML - Blackout blind (Verdunkelungsrollo)
  - RML - Roller blind (Hitzeschutzrollo)
  - FML - Pleated blind (Faltenrollo)

- **Exterior Protection**
  - MML - Awning blind (Außenrollo)
  - SML - Roller shutter (Rolladen)

- **Smart Features**
  - Model-specific recommended positions
  - Tilt via Functional Parameter 1 (direction not yet confirmed on hardware)

## Usage

### C++ API

```cpp
#include "velux/iohome_velux.h"

using namespace iohome::velux;

// Create Velux window controller
uint8_t node_id[3] = {0x64, 0x65, 0x75};
VeluxWindow window(node_id, VeluxModel::GGL_ELECTRIC);

// Enable rain protection
window.set_rain_protection(true);

// Set to ventilation position 2: the window model picks the percentage, the
// controller sends it (authenticated, with the rolling code).
controller.set_position(node_id, window.get_ventilation_position(2));

// Close because of rain: names the rain sensor (Command Originator 0x02) so it
// outranks a user command. Use Originator 0xFF only for a genuine emergency,
// not for rain - the two carry different originators and priorities.
controller.set_originator(iohome::Originator::SENSOR_RAIN);
controller.close(node_id);
controller.set_originator(iohome::Originator::USER);

// The create_*_frame() helpers (create_ventilation_frame(),
// create_rain_close_frame(), ...) only build an IoFrame for inspection and
// testing; sending goes through the public IoHomeControl API above.

// Check rain sensor
RainSensorStatus rain = VeluxWindow::parse_rain_sensor_status(&received_frame);
if (rain == RainSensorStatus::RAIN) {  // an Execute a rain sensor originated
  // Rain detected!
}
```

### ESPHome Configuration

A complete, CI-compiled example lives in
[`esphome/example-velux.yaml`](../../esphome/example-velux.yaml): a solar roof
window and a roller shutter, plus buttons for the ventilation and force presets.
The essentials:

```yaml
external_components:
  - source:
      type: local
      path: components

iown_homecontrol:
  id: iohc_hub
  cs_pin: 18
  rst_pin: 14
  dio0_pin: 26
  dio1_pin: 35          # Heltec V2 (V1: 33)
  source_address: 0x1A380B
  acei: 0x61            # command priority - see "Command priority" below
  originator: USER
  # system_key: !secret iohc_system_key   # required to drive paired actuators

cover:
  # A solar roof window (GGL/GGU Solar). Open / close / set-position through the
  # standard cover controls.
  - platform: iown_homecontrol
    name: "Roof Window"
    target_address: 0x646575

  # A roller shutter (SML). No tilt - it is open or closed.
  - platform: iown_homecontrol
    name: "Roller Shutter"
    target_address: 0x111111

# The window's own airing position is a preset, not a percentage, so it is a
# button. id(iohc_hub) expands to the hub; ventilate() sends Main Parameter
# 0xD803 to the actuator's address.
button:
  - platform: template
    name: "Roof Window Ventilation"
    on_press:
      - lambda: 'id(iohc_hub).ventilate(0x646575);'
```

Note the real config keys: the hub platform is `iown_homecontrol`, covers take a
`target_address`, and there is no `velux_model`/`device_type`/`supports_rain_sensor`
key - the product's behaviour comes from the actuator, not the gateway. The
`velux_model` enum in the C++ library is a hint the caller supplies, not
something the wire reports (see "A node's product model is not on the wire" in
[`docs/VELUX-FORMAT.md`](../../docs/VELUX-FORMAT.md)).

## Commands and Main Parameters

There is no per-action command ID for a Velux actuator. Everything - open,
close, stop, a position, the airing preset - is the one **Execute** command
(`0x00`) carrying a 16-bit **Main Parameter** that says *what* to do. The six
invented `0x58`-`0x5D` "Velux commands" never existed; see
[`docs/VELUX-FORMAT.md`](../../docs/VELUX-FORMAT.md).

| Action | Main Parameter | Library call | Notes |
| ------ | -------------- | ------------ | ----- |
| Open (fully) | `0x0000` | `open()` | `0x0000` is open/min - the relative scale counts *closure* |
| Close (fully) | `0xC800` | `close()` | `0xC800` = 51200 = 100 % closed, **not** `0xFFFF` |
| Stop | `0xD200` | `stop()` | "Current position" access method - hold where you are |
| Position | `percent × 0x0200` | `set_position(percent_open)` | Linear 0 %..100 % over `0x0000`..`0xC800`; e.g. 50 % → `0x6400` |
| Secured ventilation | `0xD803` | `ventilate()` | The window-opener airing position (locked, part-open). §14.2.1 alias; rspaargaren's Vent button sends the same value |
| Force preset | `0x6400` | `force()` | Observed on air from a real remote's dedicated button (rspaargaren "ForceOpen"). Wire-identical to a 50 % position, but a fixed preset rather than a percentage - marked observed, not spec-derived |

The Main Parameter range is documented once in
[`src/protocol/iohome_constants.h`](../protocol/iohome_constants.h) (`MP_OPEN`,
`MP_CLOSE`, `MP_STOP`, `MP_SECURED_VENTILATION`, `MP_FORCE`, and
`mp_from_percent_closed()`), and the ESPHome copy mirrors them as
`IOHC_PARAM_*`. A roller shutter uses exactly the same commands - it is a cover
that goes up and down, so open/close/position/stop are the whole vocabulary.
Slat tilt (for the blinds that have it) is the only extra: it rides in
Functional Parameter 1 while the Main Parameter holds "current position", so the
slats turn without the cover moving.

## Command priority (ACEI)

Every Execute frame carries an **ACEI** byte. Its top three bits (7-5) are the
*priority level* - the field that decides which command wins when two arrive for
the same actuator - and bit 0 (**IsValid**) must be set or the actuator
silently discards the frame.

| ACEI | Level | Meaning | Who sends it |
| ---- | ----- | ------- | ------------ |
| `0x61` | 3 | User Level 2 - "Default" | Our own captured remote, and the KLF 200 gateway. The safe default. |
| `0x43` | 2 | User Level 1 - "High" | The remote `rspaargaren/iohomecontrol` emulates. Recorded from a real frame in [`docs/commands.md`](../../docs/commands.md). Also carries Extended Info = 1. |

Both are valid remotes; a higher level only matters when something else is
contending for the actuator (a High-priority sensor overriding your commands, or
your gateway needing to override an automatic controller). The lower the level
number, the higher the priority - Protection levels 0-1 sit above every user
command, which is how a rain sensor's close outranks a user's "stay open".

Set it once on the hub:

- **ESPHome** - `acei: 0x61` (or `0x43`) in the `iown_homecontrol:` block. The
  component rejects any value with bit 0 clear.
- **C++** - `controller.set_acei(0x43)` for the exact byte, or
  `controller.set_priority(PriorityLevel::USER_LEVEL_1)` to change only the
  level and leave the rest of the byte intact.

## Supported Velux Models

### Roof Windows

| Model | Description | Rain Sensor | io-homecontrol |
|-------|-------------|-------------|----------------|
| GGL | Top-operated roof window | Optional | 1W |
| GGU | Top-operated roof window | Optional | 1W |
| GPL | Top-operated roof window | Optional | 1W |
| GPU | Top-operated roof window | Optional | 1W |
| GGL Solar | Solar powered window | Yes | 1W |
| GGU Solar | Solar powered window | Yes | 1W |
| GGL Electric (KMX) | Electric motor upgrade | Yes | 1W |
| GGU Electric (KMX) | Electric motor upgrade | Yes | 1W |

### Blinds

| Model | Type | Location | Tilt Support |
|-------|------|----------|--------------|
| DML | Blackout blind | Interior | No |
| RML | Roller blind | Interior | No |
| FML | Pleated blind | Interior | Limited |
| MML | Awning blind | Exterior | No |
| SML | Roller shutter | Exterior | No |

### Controllers

| Model | Description | Type |
|-------|-------------|------|
| KLR 200 | Remote control pad | 2W Controller |
| KLI 310 | Wall switch | 1W Controller |
| KLF 200 | Internet gateway | Gateway |

## Automation examples

These are Home Assistant automations (current `triggers:`/`actions:` syntax).
The entity names are examples - put in your own. The ESPHome component does not
provide a rain sensor entity yet, so the rain examples assume one from another
integration (a weather service or a separate sensor).

Before you use any of them, read
[Automating windows and blinds safely](../../docs/SAFE-AUTOMATION.md). In short:
the cover's state is an estimate, an automatic close is only safe where nobody
can be in the way, and the window's own rain sensor is the first line of
defence, not your automation.

### Rain: tell me first

```yaml
automation:
  - alias: "Rain while a roof window may be open"
    triggers:
      - trigger: state
        entity_id: binary_sensor.rain
        to: "on"
    conditions:
      - condition: state
        entity_id: cover.roof_window
        state: "open"
    actions:
      - action: notify.mobile_app_phone
        data:
          message: "It is raining and the roof window may be open."
```

For a window nobody can reach, add a close:

```yaml
      - action: cover.close_cover
        target:
          entity_id: cover.roof_window
```

### Heat protection: exterior blinds

Closing an *exterior* blind or shutter is low risk - nobody gets trapped in it -
which makes it a good first automation.

```yaml
automation:
  - alias: "Heat protection"
    triggers:
      - trigger: numeric_state
        entity_id: sensor.outdoor_temperature
        above: 28
    actions:
      - action: cover.close_cover
        target:
          entity_id: cover.roller_shutter
```

### Leaving home: a reminder, not an action

The window state is an estimate, so this only reminds you. For a real
"everything is closed" check, use window contacts.

```yaml
automation:
  - alias: "Windows possibly open when leaving"
    triggers:
      - trigger: state
        entity_id: binary_sensor.home_occupied
        to: "off"
    conditions:
      - condition: state
        entity_id: cover.roof_window
        state: "open"
    actions:
      - action: notify.mobile_app_phone
        data:
          message: "The roof window may still be open."
```

### Temperature-based ventilation (C++)

```cpp
uint8_t level = velux::get_recommended_ventilation(indoor_temp);
// A rough heuristic, not a building-physics model:
// < 18°C: 0 (closed), 18-22°C: 1, 22-25°C: 2, > 25°C: 3
```

## Ventilation Positions (Lüftungsstellungen)

This library offers three ventilation presets. The percentages are its own
convention, not a Velux specification - adjust them to your window:

| Position | Opening | Use Case | German |
|----------|---------|----------|---------|
| Closed | 0% | Closed | Geschlossen |
| Ventilation 1 | 10% | Light air exchange | Lüftungsstellung 1 |
| Ventilation 2 | 20% | Normal ventilation | Lüftungsstellung 2 |
| Ventilation 3 | 30% | Maximum ventilation | Lüftungsstellung 3 |
| Half Open | 50% | Moderate opening | Halb offen |
| Fully Open | 100% | Complete opening | Ganz offen |

### Recommended Usage

- **Night**: Position 1 (10%) for fresh air without cold drafts
- **Day (Winter)**: Position 2 (20%) for room air exchange
- **Day (Summer)**: Position 3 (30%) for maximum cooling
- **Cleaning**: Fully open (100%)

## Rain Sensor Integration

### Automatic Rain Detection

Windows with integrated rain sensors can automatically close when precipitation is detected:

A rain sensor is an input, not something a controller polls. There is no query
and no answer frame - what you see is the sensor *acting*: an ordinary Execute
whose Command Originator is `0x02` (RAIN). So a controller learns about rain by
watching the traffic, and the absence of rain is simply the absence of such a
frame. There is no "dry" report to wait for.

```cpp
if (VeluxWindow::parse_rain_sensor_status(&received_frame) == RainSensorStatus::RAIN) {
  // A rain sensor has just driven an actuator. The window it belongs to is
  // already closing on its own - this is a notification, not a request.
}
```

To close a window *because* of rain, name the sensor as the originator so it
outranks a user command that asked for the window to be open:

```cpp
window.create_rain_close_frame(&frame, src_node);
```

### ESPHome Rain Protection

Rain shows up on air only as an Execute frame with Command Originator 0x02
(the rain sensor). The ESPHome component does not expose it as a
`binary_sensor` yet, so there is no rain entity to automate on.

## Finding Node IDs

Every command goes to one actuator's 3-byte node address. Getting it right
matters: the broadcast address `0x00003F` moves every paired product at once.

### Method 1: Listen to the original remote (recommended)

Flash the listener firmware (see [Hardware bring-up](../../docs/HARDWARE-BRINGUP.md))
or use an RTL-SDR, then press a button on the remote that drives the window.
The **destination** address in the frame you see is the window's node address.

```bash
rtl_433 -R 189 -f 868.9M -s 1000k -g 42.1
```

Press once per product and write the addresses down with the room name.

### Method 2: KLF 200 gateway

The KLF 200's API reports an actuator address for each product it knows
(`GW_GET_NODE_INFORMATION`). Whether its web interface shows it depends on the
firmware version.

### The product label

The label carries the serial number and product code. Whether the node address
can be read off it has not been confirmed for Velux products - check it against
Method 1 before you rely on it.

## Model Detection

Automatic model detection from discovery responses:

```cpp
// Discover devices
controller.start_discovery(0xFF, 10000);

// Get discovered device
mode2w::DiscoveredDevice device;
controller.get_discovered_device(0, &device);

// What kind of product it is. The node type says "window opener"; which
// window opener - GGL, GGU, GPL - is not on the wire, so this returns a
// category, not a model number.
VeluxCategory category = velux::detect_category(
  device.node_type,
  device.manufacturer
);
```

## Troubleshooting

### Window Not Responding

1. **Check node ID**: Verify the cover's `target_address` is the window's
   3-byte node address (see "Finding Node IDs")
2. **Check system key**: Must match the installation's key. Setting
   `system_key` turns authenticated sending on; a paired window ignores
   unauthenticated frames without any sign
3. **Check rain sensor**: May prevent opening if malfunction
4. **Check limits**: Window may have position limits set
5. **Battery level**: Solar/battery windows need sufficient charge

### Rain Protection Issues

1. **Sensor calibration**: May need recalibration
2. **Sensor cleaning**: Clean sensor area on window frame
3. **False positives**: Adjust delay in automation
4. **Timing**: Allow 10-30s delay for sensor response

### Position Feedback

Most Velux windows are 1W and never report their position, so the ESPHome
cover estimates it from travel times (`assumed_state: true`, the default). For
actuators that do report status, `position_feedback: true` on the hub updates
the cover from their authenticated frames.

## Contributing

For Velux-specific features and improvements:
- Test with real Velux hardware
- Document model-specific behaviors
- Share node IDs and device types
- Report rain sensor protocols

## References

- Velux Product Documentation: https://www.velux.com
- io-homecontrol Protocol: ../../docs/linklayer.md
- Device Database: ../../docs/devices/velux/
- Reading the format without a dump: ../../docs/VELUX-FORMAT.md
- Example Configuration: ../../esphome/example-velux.yaml

## License

CC0 1.0 Universal - see the repository's [LICENSE](../../LICENSE) file.

## Disclaimer

This is an unofficial implementation. Velux and io-homecontrol are registered trademarks of their respective owners.
