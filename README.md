# uplift_jcb3512 — ESPHome external component

An ESPHome external component for **Uplift V2 / Jiecang JCB3512-100** standing-desk
controllers.

The controller does not accept UART commands. This component:

- reads height telemetry on the controller's **DTX** line (4-byte frames
  `[01 01 HI LO]`, height in 0.1-inch units), and
- emulates the OEM handset by pulling **HS0 / HS1** to GND like physical buttons.

Pins boot in high-Z (input) mode so a button is never accidentally held during
boot or flash.

## Usage

```yaml
external_components:
  - source: github://bassrock/uplift-desk-esphome@main
    components: [uplift_jcb3512]

uart:
  id: desk_uart
  rx_pin: GPIO35
  baud_rate: 9600

uplift_jcb3512:
  id: desk
  uart_id: desk_uart
  up_pin: GPIO22        # -> breakout HS1
  down_pin: GPIO27      # -> breakout HS0
  stopping_distance: 0.7
  height_min: 25.3
  height_max: 50.9
  height:
    name: "Desk Height"
    id: desk_height
```

### Config options

| Option | Required | Default | Notes |
|---|---|---|---|
| `up_pin` | yes | — | GPIO wired to HS1 (raise) |
| `down_pin` | yes | — | GPIO wired to HS0 (lower) |
| `height` | no | — | a `sensor` for live height (inches) |
| `stopping_distance` | no | `0.7` | inches before target to release the button |
| `height_min` | no | `24.0` | clamp for `move_to` |
| `height_max` | no | `50.0` | clamp for `move_to` |

### Lambda API

`start_move_up()`, `start_move_down()`, `stop()`, `move_to(float in)`,
`current_height_in()`, `has_height()`.

## Protocol credits

Jiecang RJ45 reverse-engineering from
[phord/Jarvis](https://github.com/phord/Jarvis), cross-checked against
[Rocka84/jiecang_desk_controller](https://github.com/Rocka84/jiecang_desk_controller).
