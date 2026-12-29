# Automating windows and blinds safely

A roof window that closes on its own is a different thing from a lamp that
switches off on its own. It can trap fingers, it can stay open in a storm, and
the dashboard can show it closed while it is not. This page is about the habits
that keep an automation from surprising the people in the room. Read it before
you write your first automation, not after the first surprise.

None of this replaces the manufacturer's safety instructions. Many Velux and
Somfy actuators have their own obstacle detection and rain handling; where they
do, those keep working whatever this project sends. Check your product's manual
for what yours has.

## What the dashboard shows is an estimate

Most io-homecontrol actuators are one-way (1W): they obey a command and never
answer. The ESPHome component therefore does not *know* where a window is. It
*guesses*, from the command it sent and the travel durations you configured.
That is why covers are reported as an assumed state by default.

The guess is wrong whenever something else moved the actuator:

- someone used the original remote or the wall switch,
- the window's own rain sensor closed it,
- the actuator stopped at an obstacle,
- the command was never received (1W has no acknowledgement and no retry).

So treat "closed" in Home Assistant as "we asked it to close", not as a fact.
If you need certainty - before you leave the house, for an alarm system - use an
independent sensor such as a door/window contact. `position_feedback: true`
helps only with actuators that actually report their position, which most 1W
products do not.

## Rules of thumb for automations

1. **Close automatically only where nobody can be in the way.** A window above
   head height in an empty attic is a different case from one next to a bed or
   in a child's room. If a window can be reached, prefer a notification ("rain
   is coming, close the bedroom window?") over an automatic close.
2. **Never let an automation open a window when nobody is home** unless you have
   thought through rain, wind and burglary. Opening is the riskier direction.
3. **Send to one actuator at a time.** The broadcast address `0x00003F` moves
   every paired product at once. The component rejects a cover without a
   `target_address` and warns when you use broadcast on purpose.
4. **Leave the original remote in place.** It is your fallback when Wi-Fi, Home
   Assistant or this firmware is down. Do not unpair it to "clean up".
5. **Make the person in the room win.** A press on the wall switch should not be
   undone a minute later by a schedule. Home Assistant does not see that press -
   the original remote talks to the actuator, not to this gateway - so the cover
   state will not tell you about it. Let each automation fire once at a fixed
   moment instead of re-sending its position every few minutes, and give people
   a way to pause automations, such as an `input_boolean` you check in every
   window automation.
6. **Use the actuator's own safety features.** A Velux window with a rain sensor
   closes on rain by itself. Your automation is a second line, not the first.
7. **Test with someone watching.** Run a new automation once by hand while you
   stand next to the window, before you let a trigger fire it.

## Priority: who wins when two commands arrive

Every command carries a priority (the ACEI byte) and an originator (user, rain
sensor, timer, emergency ...). An actuator obeys the higher priority. The
defaults - `acei: 0x61`, `originator: USER` - make this gateway behave like an
ordinary remote. Do not raise them to win against a rain sensor: if a sensor
keeps closing a window you want open, the sensor is usually right.
`EMERGENCY` is for real emergencies only.

## A good first automation

This Home Assistant automation does not move anything. It tells you that a
window is probably open while it starts to rain, and leaves the decision to
you. It assumes a rain sensor and a notification service that you already have
in Home Assistant.

```yaml
automation:
  - alias: "Rain while the roof window may be open"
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

Once you trust it, you can add a `cover.close_cover` action - for a window that
nobody can reach.
