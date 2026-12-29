<div align="center" width="100%">

[![iown-homecontrol Telegram](https://img.shields.io/badge/Telegram-Join-5865F2?style=for-the-badge&logo=telegram)](https://t.me/iownHomecontrol) [![iown-homecontrol Discord](https://img.shields.io/badge/Discord-Join-5865F2?style=for-the-badge&logo=discord)](https://discord.gg/MPEb7dTNdN)

---

# iown-homecontrol

*io-homecontrol*&reg; [Documentation](docs/README.md) & Implementation in support of<br/><a href="https://www.somfy-group.com/en-en/news/2018-01-04-somfy-launches-its-so-open-with-somfy-program-allowing-easier-access-to-smart-home-soluti">Somfy's "So Open" commitment</a>

</div>

## Start here

| You want to ... | Read |
|---|---|
| move your Velux or Somfy product from Home Assistant | [Getting started](docs/GETTING-STARTED.md), then [Automating safely](docs/SAFE-AUTOMATION.md) |
| understand how io-homecontrol works | [Documentation](docs/README.md): radio, link layer, commands |
| help with hardware tests | [Hardware bring-up](docs/HARDWARE-BRINGUP.md) |
| know what is finished and what is not | [Production readiness](PRODUCTION_READINESS.md) |

## Status

> **Current: Beta** — the protocol layer is verified against the captures in
> [`docs/linklayer.md`](docs/linklayer.md) and covered by host-run unit tests,
> and the core path is now confirmed on real hardware: on a Heltec V4 a physical
> actuator pairs, obeys its cover commands (it actually moves) and its frames
> decode correctly. Coverage is still one board and a limited set of actuators,
> and the direction of Functional Parameter 1 (tilt) on slatted products is
> unconfirmed.
> See [PRODUCTION_READINESS.md](PRODUCTION_READINESS.md) for the detailed
> assessment and [docs/SECURITY-MODEL.md](docs/SECURITY-MODEL.md) for what the
> authentication does and does not protect against.
>
> **Have a board and an actuator?** [docs/HARDWARE-BRINGUP.md](docs/HARDWARE-BRINGUP.md)
> is the step-by-step. The firmware in `src/main.cpp` sweeps the three channels,
> prints every packet it hears as plain hex and says so in as many words when the
> radio does not answer over SPI. The one open question a fresh capture still
> settles is the direction of Functional Parameter 1 on a tilting blind.

### Protocol Documentation
- [X] [Document Layer 1](docs/radio.md) - Physical Layer (RF, modulation, frequencies)
- [X] [Document Layer 2](docs/linklayer.md) - Link Layer (frames, CRC, encryption)
- [X] [Document Layer 3](docs/commands.md) - Command Layer
  - [X] io-homecontrol Packet Definition (Kaitai Struct: 90%)
  - [X] Standard commands
  - [X] Advanced commands (Discovery, Auth, Pairing)
  - [ ] EMS2 Frame/CarrierSense: Infos needed!
- [X] [Documentation](docs/README.md)
  - [ ] MkDocs config (site not yet published)
  - [X] Device serial and QR/Barcode format

### Library
- [X] C++ Protocol Library (`src/protocol/`)
  - [X] CRC-16/KERMIT calculation and verification
  - [X] AES-128 (mbedTLS on ESP32, bundled software AES elsewhere)
  - [X] MAC generation and constant-time verification (1W and 2W)
  - [X] Frame construction and parsing (bounds checked, sanitizer tested)
  - [X] Rolling code management and replay protection (`ReplayGuard`)
  - [X] 2W mode features (frequency hopping, challenge-response, beacon handling)
  - [X] CSPRNG-backed challenge and key generation
- [X] Protocol constants and command definitions (`src/protocol/iohome_constants.h`)
- [X] High-level controller (`src/IoHomeControl.h/.cpp`)
- [X] Velux-specific support (`src/velux/`)
  - [X] Predefined ventilation positions (Lüftungsstellungen 1-3)
  - [X] Rain sensor integration
  - [X] All models: GGL, GGU, GPL, GPU (Solar, Electric)
  - [X] Blind models: DML, RML, FML, MML, SML

### Integration
- [X] [ESPHome](#esphome) component for Home Assistant (covers, tilt, diagnostics)
- [X] RadioLib integration (SX127x incl. RFM95, SX126x)
- [X] [rtl_433](https://github.com/merbanan/rtl_433/blob/master/src/devices/somfy_iohc.c) - RF decoder
- [X] Python crypto test suite
- [X] ESPHome: authenticated 1W frames
- [X] Rolling code persistence across reboots (NVS, batched writes)
- [X] Unit test suite (`./tools/run_native_tests.sh`)
- [X] ESPHome: 2W challenge-response handshake (behind `two_way: true`)
- [X] Core path verified on physical hardware (Heltec V4); FP1 tilt direction still open
- [ ] Simple [MicroPython](https://micropython.org/) implementation
- [ ] Expose as ZigBee device for HomeAssistant integration
- [ ] Expose as HomeKit device (HomeSpan?)

### Firmware Analysis
- [X] Reverse official Somfy iohc Firmware
  - [X] Renode: Emulate Firmware
  - [X] Custom IDA Pro Loader
  - [X] Custom SVD file for Ghidra/IDA Pro
  - [X] Extract Si4461 config
- [ ] Reverse Actuator Firmware: STILL MISSING! Can you provide one?

> [!IMPORTANT]
> We need your help implementing the protocol! Please contact us!

## Implementation

LoRa32 boards (HelTec/LilyGo) are the main target platform cause they work out of the box: Connect USB and flash via web interface (work in progress).

If you want to port the library to a non-ESP32 platform you should consider the following:

- Non-Volatile Storage needed
- Optional: AES engine (if you want to test your neighbors security)

> [!TIP]
> Got a RTL-SDR? Use [rtl_433](https://github.com/merbanan/rtl_433) to decode io-homecontrol: `rtl_433 -R 189 -f 868.9M -s 1000k -g 42.1`

### Building and testing

The firmware is built with [PlatformIO](https://platformio.org/):

```sh
pio run                       # build for the default board
pio run -e ttgo-lora32-v21    # or another board from platformio.ini
```

The protocol library also runs on the host, which is where the tests live.
They need nothing but a C++17 compiler and take a couple of seconds:

```sh
./tools/run_native_tests.sh              # every suite
./tools/run_native_tests.sh test_frame   # a single suite
```

AddressSanitizer and UndefinedBehaviorSanitizer are on by default - the frame
parser eats attacker-controlled bytes, so a sanitizer report there is a real
finding. Set `IOHOME_NO_SANITIZERS=1` to turn them off.

`pio test -e native` runs the same sources against the upstream Unity
framework, if you would rather use PlatformIO's runner.

### ESPHome

An [ESPHome](https://esphome.io) external component is available for integration with [Home Assistant](https://www.home-assistant.io/). This enables controlling io-homecontrol devices (blinds, shutters, etc.) directly from Home Assistant using an ESP32 + LoRa radio module.

> [!WARNING]
> The ESPHome component is still experimental. The core path is now confirmed on
> real hardware - on a Heltec V4 a physical actuator pairs, obeys its cover
> commands (it actually moves) and its frames decode correctly - but coverage is
> one board and a limited set of actuators, and the FP1 tilt direction on
> slatted products is still unconfirmed. Treat it as beta, not proven across
> every device.

Frame reception, authenticated 1W cover commands, tilt and diagnostic sensors
are supported. The 2W challenge-response handshake is wired in behind
`two_way: true`: the component challenges the actuator and MACs each command
against that session.

New to this? [Getting started](docs/GETTING-STARTED.md) walks through the
whole path, from flashing the board to a product that moves. The short version:
add this to your ESPHome YAML configuration:

```yaml
external_components:
  - source:
      type: git
      url: https://github.com/thoscut/iown-homecontrol
      ref: main
    components: [iown_homecontrol]

iown_homecontrol:
  id: iohc_hub
  cs_pin: 18
  rst_pin: 14
  dio0_pin: 26
  dio1_pin: 35   # Heltec V2 (V1: 33)
  radio_type: SX1276
  frequency: 868.95

  # Actuators only obey authenticated frames once paired. Keep the key in
  # secrets.yaml - anyone holding it can operate every actuator you own.
  # Setting the key also turns authenticated sending on.
  system_key: !secret iohc_system_key

cover:
  - platform: iown_homecontrol
    name: "Living Room Blind"
    target_address: 0x123456   # REPLACE with the actuator's own address
    full_open_duration: 30s
    full_close_duration: 30s
```

See [`esphome/example.yaml`](esphome/example.yaml) for a complete configuration
example with board-specific pin mappings, tilt and diagnostic sensors.

The component needs an ESP32 on the Arduino framework (RadioLib is driven
through its Arduino HAL). ESPHome defaults to ESP-IDF on the ESP32, so say so
explicitly, or the configuration is rejected:

```yaml
esp32:
  board: heltec_wifi_lora_32_V2
  framework:
    type: arduino
```

To pair, put the actuator in learn mode and call `id(iohc_hub).send_1w_pairing()`
from a button lambda (`send_1w_remove()` unpairs):

```yaml
button:
  - platform: template
    name: "Pair io-homecontrol actuator"
    entity_category: config   # keeps it off the everyday dashboard
    on_press:
      - lambda: 'id(iohc_hub).send_1w_pairing();'
```

> [!NOTE]
> **Upgrading from an earlier version?** Two defaults changed. Every cover now
> needs its own `target_address`; it used to fall back silently to the broadcast
> address `0x00003F`, which moves every paired product. And a configured
> `system_key` now turns authenticated sending on; add
> `encryption_enabled: false` only if you really want plain frames. The
> [changelog](CHANGELOG.md) lists every change that affects your configuration.

> [!CAUTION]
> Before you let Home Assistant move a window on its own, read
> [Automating windows and blinds safely](docs/SAFE-AUTOMATION.md). The cover's
> state is an estimate, not a measurement, and a closing window can trap
> fingers.

`key_capture: true` logs a key that a 1W controller broadcasts in key-copy mode -
in clear text, so switch it off afterwards. With `key_capture` off, key-transfer
frames are also kept out of the DEBUG/VERBOSE hex logs.

### Compatible Hardware

The recommended method is to use a LoRa32 board from HelTec or LilyGo. But there are many other boards, modules and combinations which work.

Be aware to use a device with support for FSK modulation in the 868 MHz band. That's it.

<div align="center" width="100%"><!-- TODO Devices... don't forget the radiolib readme -->

If not explicitly mentioned every board version is supported.

| [HelTec](https://heltec.org/product-category/lora/lrnode/esp32-lora/)     | [LilyGo](https://www.lilygo.cc/collections/lora-or-gps) | AdaFruit                                                                                                                                                                       | Other                                                                                                                                   |
| :-----------------------------------------------------------------------: | :-----------------------------------------------------: | :----------------------------------------------------------------------------------------------------------------------------------------------------------------------------: | :-------------------------------------------------------------------------------------------------------------------------------------: |
| [WiFi LoRa32](https://heltec.org/project/wifi-lora-32-v3/)                | LoRa32                                                  | [ESP32 Feather](https://www.adafruit.com/product/5900)<br/>+<br/>FeatherWing [RFM95W](https://www.adafruit.com/product/3231)<br/>(not the RFM69HCW: SX1231 is unsupported) | [FireBeetle ESP32](https://www.dfrobot.com/product-1590.html)<br/>+<br/>[LoRa 868MHz- Cover](https://www.dfrobot.com/product-1831.html) |
| [Wireless Bridge](https://heltec.org/project/wireless-bridge/)            | T-Beam                                                  |                                                                                                                                                                                |                                                                                                                                         |
| [Wireless Tracker](https://heltec.org/project/wireless-tracker/)          | T3-S3                                                   |                                                                                                                                                                                |                                                                                                                                         |
| [Wireless Stick](https://heltec.org/project/wireless-stick-v3/)           | T-Watch S3                                              |                                                                                                                                                                                |                                                                                                                                         |
| [Wireless Stick Lite](https://heltec.org/project/wireless-stick-lite-v2/) |                                                         |                                                                                                                                                                                |                                                                                                                                         |

</div>

## Protocol <!-- TODO write a absolute minimal intro but with all information needed to have a basic understanding -->

| Channel | Mode  | CENTER         | Start     | End       |
| ------: | :---: | :------------: | :-------: | :-------: |
| 1       | 2W    | **868,25 MHz** | 868,0 MHz | 868,6 MHz |
| 2       | 1W/2W | **868,95 MHz** | 868,7 MHz | 869,2 MHz |
| 3       | 2W    | **869,85 MHz** | 869,7 MHz | 870,0 MHz |

io-homecontrol (iohc) is a half-duplex protocol in the 868 MHz band with 2 modes.

- ↑ 1W (OneWay): Uni-Directional (1 Channel)
- ⇅ 2W (TwoWay):  Bi-Directional (3 Channels)
- Modulation: FSK with 19,2 kHz deviation (Encoding: NRZ)
- Data/Baud Rate: 38400 bps (Encoding: UART 8N1)
- Frequency Hopping (FHSS): 2,7ms (Patent: 3ms) per Channel

### Protocol Details <!-- TODO: Link docs -->

- [Documentation](docs/README.md)
  - Layer 1: [Radio](docs/radio.md)
  - Layer 2: [Link Layer](docs/linklayer.md)
  - Layer 3: [Commands](docs/commands.md)

## Appendix

<details markdown><summary>Appendix</summary>

### iohc Alliance Background & History

Since this is not of interest to most people, it is behind a collapsed section:

<details markdown><summary>iohc Alliance Background & History</summary><br/><br/>

There is a low level software library that's accessible to members of the iohc alliance. Gateways ("Boxes") like the *TaHoma*/*Cozytouch*/etc. are just a "whiteware" product from *Overkiz*. The mobile apps are built by *Modulotech*. *Overkiz*, *Somfy* and *Modulotech* are owned by *Atlantic*.

The first manufacturer id was given to *Velux*. The initial alliance consisted of *Velux*, *Somfy* and *Honeywell*. From looking at the timeline my best guess would be that Somfy "invented" a new protocol but needed a stronger partner to get a bigger market share for their newly invented protocol.

They approached *Velux* and exchanged some patents. After their lawyers had a look at those patents they realized that *Honeywell* held some important patents without which they would never make it to market. So they made them an offer to join the alliance in exchange for the patents as they predicted a big market share (Velux is the market leader in Europe). Honeywell only ever produced one gateway and seems to have implemented their own version of iohc named EvoHome (Protocol: Ramses II).

> Fun Facts:
>
> iohc is only really used in Europe. For the American market they use either RTS (433 MHz) or a separate 2.4 GHz implementation with a much shorter range.
>
> From the first 12 iohc alliance members only two use iohc to this day: *Somfy* and *Velux*. Everyone else quickly realized that using such an obscure protocol is a dead end with no benefits which is costing them a lot of money.

<!-- TODO Link to oem devices´md -->

- Overkiz KizBox/MiniBox Whiteware Examples
  - Cozytouch Branding: Atlantic, Thermor
  - Cotherm I-Vista
  - Hitachi HI-KUMO
  - Nexity Eugénie
  - Rexel Energeasy Connect
  - Somfy Connexoon, TaHoma

- iohc Alliance Members without any iohc products
  - SecuYou
  - Assa Abloy
  - niko
  - WindowMaster
  - Renson
  - Ciat
  - Honeywell
  - Hörmann
  - Ehret (VOLETRONIC io)
  - Alulux
  - SIMU
  - ExtremeLine (?)

#### iohc Quotes

<details markdown><summary>Quotes</summary>

Taken from the FAQ on the io-homecontrol homepage (which is offline .. of course it is^^)

> Encryption: the key to security - How does it work?
>
> Each io-homecontrol installation has its own encryption key, which is present in all io products in the home. This key is automatically activated when the installation is first used. The emitter (remote control) issues its encryption key to the receiver (e.g. roller shutter) once and once only.
>
> - For each command issued by the remote control, the receiver generates and sends back to the emitter a random number generated from a range of several billions.
> - The emitter and receiver both perform automatic calculations based on this random number and the encryption key.
> - If the results of these two calculations are identical, the emitter and receiver must have the same key, and the command (e.g. close the shutter) can therefore be carried out (e.g. close the shutter). The emitter is then informed that the command has been carried out.
>
> The encryption key is "buried" among these exchanges between emitters and receivers, making it undetectable.
>
> Bei der ersten Benutzung tauschen Fernbedienung (Sender) und Produkt (Empfänger) einen 128-Bit-Verschlüsselungscode aus und verbinden ihn bei jeder neuen Aktion mit einer zufällig gewählten Zahl. Daraus errechnet sich ein Code, den Sender und Empfänger miteinander abgleichen. Nur bei Übereinstimmung reagiert das Produkt auf die geforderte Aktion. Durch diesen Sicherheitsmechanismus wird die Reaktion auf einen fremden Sender ausgeschlossen. Die neue Anwendung sucht automatisch nach bereits bestehenden Produkten und berücksichtigt diese bei ihren Aktionen. Bevor Sender und Empfänger miteinander kommunizieren, wird die Verfügbarkeit des Kanals überprüft. Sollte eine Bandbreite überlagert oder besetzt sein, wartet die Anwendung vor der Kommunikation auf das Freiwerden der Frequenz (Listen before Talk) oder weicht auf einen der anderen Kanäle aus (Adaptive Frequency Agility).

</details>

#### iohc History

<details markdown><summary>Quotes</summary>

- Initiative was created in 2002
- Launched in July 2005 by Somfy, Velux and Honeywell
- First companies to adopt: Hörmann, Assa Abloy, Niko, Renson, Windowmaster
  - [Velux PR: Assa Abloy becomes new ioHome member](https://press.velux.com/assa-abloy-becomes-a-new-member-of-io-homecontrol/)

##### Trademark

The Trademark is held by VKR Holding A/S (Denmark) which also owns Velux. This explains why Velux has the first Manufacturer ID.

- Trademark History
  - Trademark Priority: 2002-06-27 (France: 023171386)
  - Filing: 2002-12-20
  - Published for Opposition: 2004-05-04
  - Registration: 2007-08-07

</details></details>

### Links

<details markdown><summary>Links</summary>

- Online Discussions
  - [rtl_433: Add new decoder for Velux shutter remote control - io-homecontrol protocol](https://github.com/merbanan/rtl_433/issues/1376)
  - [RFHEM: Somfy Smoove io remote 868.25 MHz](https://github.com/RFD-FHEM/RFFHEM/issues/984)
  - [OpenHAB: Io-homecontrol / velux - something's in the bush](https://community.openhab.org/t/io-homecontrol-velux-somethings-in-the-bush/11413)
  - Velux Blinds
    - [No KUX, just Loxone](https://smarthome.exposed/controlling-velux-windows/)
    - [Velux SML Rolläden „ablernen" bzw. resetten](https://wolf-u.li/5920/velux-sml-rollaeden-ablernen-bzw-resetten/)
    - [snipsvelux](https://github.com/Psychokiller1888/snipsvelux)
    - [VeluxIR](https://github.com/zschub/VeluxIR) - IR protocol for old Velux remotes
- Kizbox Rooting
  - TaHoma: [Somfy TaHoma Jailbreak](https://github.com/Aldohrs/tahoma-jailbreak)
  - Connexoon: [No clouds, just sunshine. Disconnecting Somfy Connexoon from the cloud.](https://blog.unauthorizedaccess.nl/2021/04/07/no-clouds-just-sunshine.html)
  - CozyTouch: [CozyTouch Rooting the CozyTouch aka KizBox Mini](https://www.lafois.com/2020/11/07/rooting-the-cozytouch-aka-kizbox-mini-part-1/)
- FCC: [VELUX America Inc.](https://fccid.io/XSG)
- [FLOSS @ Overkiz](https://floss.overkiz.com)
  - [Device Tree from a KizBox](https://github.com/torvalds/linux/blob/master/arch/arm/boot/dts/microchip/at91-kizbox.dts)

</details></details><div align="center" width="100%">

---

## Contributors <!-- TODO Add all Names/Projects which helped -->

**Thanks to everyone who helped in gathering all the information that makes up this repo!**

Since there are so many people who helped with the "opening" of the protocol i will try my best to name everyone involved. If you want your name on here or deleted then drop me a message.

</div>
