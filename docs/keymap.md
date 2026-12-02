# Change the keymap

Edit [uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap).
Each layer has 74 bindings in physical key order. The Base layer is a
useful guide to the positions. Each action and its arguments count as
one binding. Keep the order and number of bindings when changing a key.

## Change a key

1. Find the key in the Base layer. For example, `[` is `&kp LBKT`.
2. Find the same position in the layer you want to edit. For example,
   that position in the Fn layer is `&kp F16`. Replace it with
   `&kp F18` to make Fn+`[` send F18.
3. Rebuild and flash the firmware. See the [build commands](../README.md).

Use `&kp` for a key or a media action. Use `&trans` to let a lower active
layer handle the key. Use `&none` to block the key at that position.

Fn+Esc uses the physical Fn and Esc positions for the input lock.
Changes to their bindings still apply when they are used on their own.

## Default controls

- **Base** has letter keys, media controls, mouse buttons and the trackball.
- **Fn** adds function keys and navigation. Fn+`[` sends F16 and
  Fn+`]` sends F17. Hold Fn or Select to scroll with the trackball.
- **Precision** toggles with Fn + trackball click. Normal pointer motion
  uses acceleration and a short glide after a fast flick. The
  [Devicetree binding](../dts/bindings/input/clockworkpi,uconsole-trackball.yaml)
  lists the curve settings.
- **Gamepad** toggles with Fn+G. The D-pad drives two axes. A, B, X, Y,
  Select, Start, L and R send buttons 1 through 8.
- **Lock** toggles with Fn+Esc. It stops keyboard and trackball input and
  turns off the backlight.

## Backlight

Fn+Space cycles brightness and sends `KEY_KBDILLUMTOGGLE` to Linux.
After five seconds with no key or trackball
activity, the backlight fades to off over two seconds. A key press or
trackball movement restores the chosen level at once. A held key keeps
the light on.
