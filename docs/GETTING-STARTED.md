# Getting started: from an empty board to a moving window

This guide takes you from a bare LoRa board to one io-homecontrol window, blind
or shutter that you can move from Home Assistant. It uses the ESPHome
component, because that is the shortest path. Plan for an evening. You do not
need to understand the protocol; each step says what a pass looks like, so you
always know whether to go on.

> [!NOTE]
> This project is beta. The steps below are confirmed on a Heltec V4 with a
> Velux actuator. Other boards and products are likely to work but are less
> tested. Your original remote keeps working throughout - do not unpair it.

## What you need

- An ESP32 LoRa board with an 868 MHz radio, for example a Heltec WiFi LoRa 32
  (V2, V3 or V4) or a LilyGO LoRa32. See
  [Hardware bring-up](HARDWARE-BRINGUP.md#0-what-you-need) for the full list.
- ESPHome, either as the Home Assistant add-on or on your computer.
- One io-homecontrol product and its original remote.
- About 30 minutes for the first flash, longer if the board is new to you.

## Five words you will meet

| Word | What it means here |
|------|--------------------|
| **Node address** | Every io-homecontrol device has a fixed 3-byte address, written like `0x1A380B`. Commands go to one address. `0x00003F` is *broadcast*: every device obeys it. |
| **System key** | A 16-byte secret shared by your remotes and your products. A product only obeys a command signed with a key it knows. Treat it like a house key. |
| **Pairing** | Teaching a product a new remote. Here, the "remote" is your ESP32. |
| **1W / 2W** | One-way products only listen; two-way products answer. Most Velux windows and blinds are 1W, so Home Assistant estimates their position. |
| **Rolling code** | A counter in every command, so a recorded command cannot be replayed. The component stores it in flash for you. |

## Step 1: flash the board and check the radio

1. Copy [`esphome/example.yaml`](../esphome/example.yaml) and keep the pin block
   that matches your board (the comment at the top lists the common boards).
2. Leave `system_key` commented out for now. Without a key the board only
   listens, which is what you want at this point.
3. Flash it and open the log.

**Pass:** the log shows `io-homecontrol initialized on 868.95 MHz` and no
`Radio initialization failed` error. The configuration block above it lists
`Authentication: off` - right for now.
**Fail:** almost always wrong pins. Compare them with the table in the example
or in [Hardware bring-up](HARDWARE-BRINGUP.md).

## Step 2: hear your remote

Set `logger: level: DEBUG`, then press a button on the original remote, near
the board.

**Pass:** each press logs an `RX frame` line, and the *Frames Received*
sensor goes up. **Fail:** check that `frequency` is `868.95` and that the antenna is
connected. A board that sends without an antenna can damage its radio.

## Step 3: find your actuator's address

In the frames from Step 2, the **destination** address is the product's node
address. Press the remote once per product and write the addresses down with
the room name - for example *bedroom window = 0x646575*.

If you cannot tell which address is which, press only one product's button and
watch which address appears.

## Step 4: get a system key

Give the board its own new key: generate 16 random bytes, for example with
`python3 -c "import secrets; print(secrets.token_hex(16))"`. In Step 5 you pair
the board as an additional remote, and your existing remotes keep working with
their own key.

> [!TIP]
> Advanced: `key_capture: true` logs the key an existing 1W remote sends while
> it pairs. That is useful for analysis, but it does not save you Step 5 - the
> product learns a remote by its address *and* key, and the board has its own
> address. Switch `key_capture` off straight afterwards: the key is in the log
> in clear text.

Put the key in `secrets.yaml`, never in the main file:

```yaml
# secrets.yaml
iohc_system_key: "replace with your 32 hex characters"
```

and enable it in the hub configuration:

```yaml
iown_homecontrol:
  # ...
  system_key: !secret iohc_system_key
```

Setting the key also switches on authenticated sending.

> [!WARNING]
> A pairing frame carries the key, masked with a constant that every device
> knows. Anyone listening while you pair can learn it. Pair with the board close
> to the product, and pair rarely. [Security model](SECURITY-MODEL.md) explains
> why.

## Step 5: pair the board with the product

1. Add a pairing button, kept off the everyday dashboard:

   ```yaml
   button:
     - platform: template
       name: "Pair io-homecontrol actuator"
       entity_category: config
       on_press:
         - lambda: 'id(iohc_hub).send_1w_pairing();'
   ```

2. Put the product into its learn mode as its manual describes (often called
   "add a remote control"). This usually involves the existing remote - on a
   Velux KLI 31x wall switch, for example, the gear button on its back.
3. Press the pairing button while the product is in learn mode.

**Pass:** many products acknowledge with a short movement; otherwise go on to
Step 6 and see whether the product obeys. **Fail:** the learn
window may have closed - they are short. Start again from 2.

## Step 6: add the cover and test it by hand

```yaml
cover:
  - platform: iown_homecontrol
    name: "Bedroom Window"
    target_address: 0x646575   # the address from Step 3
    full_open_duration: 40s    # time a full open with a stopwatch
    full_close_duration: 40s   # and a full close
```

Flash again, then stand next to the product and use the cover in Home
Assistant: open, stop, close, then a position such as 50 %.

**Pass:** the product moves the way the dashboard says.

## When something does not work

| What you see | Likely cause | What to do |
|--------------|-------------|------------|
| Nothing in the log when you press the remote | Wrong pins, wrong frequency or no antenna | Steps 1 and 2 |
| Frames arrive, but the product ignores your commands | Wrong `target_address`, or the board is not paired | Steps 3 and 5 |
| The *MAC Errors* sensor goes up when you press the original remote | The board's key differs from the remote's | Expected: your board has its own key. Only frames from the board's own pairings verify |
| `'target_address' is a required option` | The cover has no address | Add the address from Step 3 |
| The dashboard says closed, the window is open | 1W products do not report back; someone used the remote | Expected - see [Safe automation](SAFE-AUTOMATION.md) |

## Where to go next

- [Automating windows and blinds safely](SAFE-AUTOMATION.md) - read before your
  first automation.
- [`esphome/example-velux.yaml`](../esphome/example-velux.yaml) - ventilation
  and other Velux presets.
- [Security model](SECURITY-MODEL.md) - what the key protects and what it does
  not.
