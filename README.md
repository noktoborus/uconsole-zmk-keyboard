# uConsole ZMK keyboard

ZMK firmware for the stock ClockworkPi uConsole keyboard with USB
keyboard, mouse and gamepad support.

The USB product name is `uConsole Trackball`. The keyboard and
media keys share HID interface 0. The gamepad uses interface 1. The
trackball uses interface 2 and sends standard mouse reports.
The standard systemd mouse database uses `Trackball` in the name
to set `ID_INPUT_TRACKBALL=1` for the pointer.
Update [Sway bindings](docs/sway.md) that use the old keyboard name.

## Build and flash

Run these commands from the project directory.

```sh
docker compose build           # Build only the toolchain image.
docker compose run --rm build  # Run make build to compile the firmware.
```

For Podman, use `podman compose` in both commands. Repeat only the
second command after editing the firmware. The service keeps the west
workspace in a named volume. The image uses Arm GNU Toolchain 14.3.Rel1.
GitHub Actions caches the west sources by the hash of `west.yml`.
Each run updates the sources and builds the firmware from scratch.

In a prepared Zephyr environment, run `make build` directly. It runs
`make update` to fetch the sources, builds for `uconsole_keyboard` and
copies the binary and link map to `build/zephyr/`.

The firmware is written to `build/zephyr/zmk.bin`. Flash it with the
keyboard in DFU mode.

```sh
dfu-util -w -d 1eaf:0003 -a 2 -D build/zephyr/zmk.bin -R
```

[MIT license](LICENSE)

## Default keymap

Run `python3 scripts/draw-keymap` from the project root to regenerate the
diagram after editing the keymap.

![Physical key positions and bindings for Base, Fn, Gamepad and Mouse](docs/keymap.svg)

Numbers show positions in `bindings`, starting from 0. Blue keys change layers.

| Label | Action |
| --- | --- |
| `A` | Send the A keycode. |
| ▲ Fn or ▲ Mouse | Use the layer while holding the key. |
| Gamepad / Toggle | Press once to enter Gamepad and again to leave it. |
| JS | Send a gamepad input. |
| ▽ | Use the binding on the next active layer below. |
| `none` | Do nothing. |

## Key combinations

| Keys | Action |
| --- | --- |
| Fn + G | Toggle Gamepad with either Fn key. Entering Gamepad turns off Mouse. |
| Hold Select in Base | Use Mouse while held. Select sends no key to the host. |
| Hold Fn and move the trackball | Scroll horizontally or vertically. |
| Fn + middle click | Toggle Keyboard Raw in Mouse or Trackball Raw in other layers. |
| Fn + W | Send F18 for a host Wi-Fi shortcut (Sway keycode 196). |
| Fn + B | Send F19 for a host Bluetooth shortcut (Sway keycode 197). |
| Shift + Volume | Raise volume. Either Shift works. |
| Fn + Esc | Send F23 on lock and F22 on unlock. Uses the physical Fn and Esc positions. |
| Hold one Fn and press the other | Reboot the keyboard and open the short DFU window. [Recovery guide](docs/unbrick.md). |

In Gamepad, Select and Start work independently. Pressing them together
sends both buttons to the game.

Only two combinations require pressing the keys within 50 ms.
Both work in Base and Mouse.

| Keys | Action |
| --- | --- |
| All four arrows | Toggle Mouse. |
| Left + right mouse buttons | Hold the middle mouse button until either button is released. |

The keyboard uses Zephyr NVS to save the selected backlight level,
Trackball Raw, Keyboard Raw and Gamepad in flash. Wait a second after a change
before unplugging the keyboard. The keyboard and trackball always
start unlocked.

## Mouse layer

Hold Select for temporary Mouse control. Press all four arrows together
to keep Mouse on or turn it off. Releasing Select leaves a latched Mouse
layer on. A single arrow can take up to 50 ms to respond while the keyboard
waits for the other arrows. A reboot from Mouse returns to Normal.
See [mode changes](docs/layers.md#mode-changes) for all transitions.

Hold two arrows to move diagonally. Opposite arrows cancel each other.
The trackball scrolls in Mouse. Hold Fn to scroll with the arrows too.
Release the arrows to stop without glide.

In Mouse, hold Fn and press the trackball to switch between two speeds.

- Accelerated (default) uses the [trackball curve](docs/trackball.md).
  The time between virtual ticks falls from 40 to 4 ms over 800 ms.
- Keyboard Raw sends one count per tap and repeats every 8 ms while held.

The trackball keeps its own speed setting.

## Backlight

Fn+Space cycles brightness and sends `KEY_KBDILLUMTOGGLE` to Linux.
At startup the light stays off until USB is ready and you press a key
or move the trackball. After five seconds without input, the backlight
fades out over two seconds. A held key keeps the light on.

On USB suspend the light flashes twice and stays off. Key presses and
trackball movement cannot turn it back on while USB is suspended.
On resume the light flashes three times, returns to the chosen level
and starts the idle timer. Each flash uses full brightness. Flashes
and gaps last 200 ms each. The light stays off if the keyboard is
locked or the chosen brightness is zero.

## Documentation

- [Change the keymap](docs/keymap.md)
- [Add or remove layers](docs/layers.md)
- [Recover the keyboard firmware](docs/unbrick.md)
- [Trackball acceleration](docs/trackball.md)
- [Trackball scrolling and the Mouse key](docs/trackball-scroll.md)
- [Disable the touchscreen with Fn+Esc in Sway](docs/sway.md)
