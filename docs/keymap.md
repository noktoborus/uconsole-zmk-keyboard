# Change the keymap

Edit [uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap).
Each layer has 74 bindings in physical key order. The Base layer is a
useful guide to the positions. Each action and its arguments count as
one binding. Keep the order and number of bindings when changing a key.

## Default layers

Run this command from the project root to regenerate the diagram after
editing the keymap.

```sh
python3 scripts/draw-keymap
```

![Physical key positions and bindings for Base, Fn and Gamepad](keymap.svg)

Numbers show positions in `bindings`, starting from 0. ▽ means the next
active layer below handles the key. To add a layer, see the
[example diff](keymap-layer.md).

## Key combinations

| Keys | Action |
| --- | --- |
| Hold Fn or Select and move the trackball | Scroll horizontally or vertically. [Change the scroll key](trackball-scroll.md). |
| Fn + middle click | Toggle Trackball Raw. [Trackball acceleration](trackball.md). |
| Select + Start within 50 ms | Toggle Gamepad. The combo consumes both presses. |
| Shift + Volume | Raise volume. Either Shift works. |
| Fn + Esc | Toggle the input lock. Uses the physical Fn and Esc positions. |
| Hold one Fn and press the other | Reboot the keyboard and open the short DFU window. [Recovery guide](unbrick.md). |

The keyboard uses Zephyr NVS to save the selected backlight level,
Trackball Raw, Gamepad, and Lock in flash. Wait a second after a change
before unplugging the keyboard. If it starts locked, press Fn+Esc to
unlock it.

## Backlight

Fn+Space cycles brightness and sends `KEY_KBDILLUMTOGGLE` to Linux.
After five seconds with no key or trackball
activity, the backlight fades to off over two seconds. A key press or
trackball movement restores the chosen level at once. A held key keeps
the light on.
