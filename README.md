# uConsole ZMK keyboard

ZMK firmware for the stock ClockworkPi uConsole keyboard with USB
keyboard, mouse and gamepad support.

## Build with Compose

Run from the project directory with Podman Compose or Docker Compose.

```sh
podman compose run --rm build
```

```sh
docker compose run --rm build
```

The container uses the Nix flake. Compose volumes cache Nix and west
dependencies.

## Build with Nix

```sh
nix develop --command ./scripts/build
```

## Build with west

Run in a prepared Zephyr build environment with `west` and an ARM
toolchain. The script uses `arm-none-eabi-gcc` by default.

```sh
./scripts/build
```

All three methods write `build/zephyr/zmk.bin` and `build/zephyr/zmk.map`.
With the keyboard in DFU mode, flash the image at alt 2.

```sh
dfu-util -w -d 1eaf:0003 -a 2 -D build/zephyr/zmk.bin -R
```

## Layout

- **Base** has the letter keys, media controls, mouse buttons and trackball.
- **Fn** adds function keys and navigation. Hold either Fn key to scroll
  with the trackball. Hold Select to scroll from the base layer.
- **Precision** toggles with Fn + trackball click. Normal pointer motion
  uses acceleration and a short glide after a fast flick. The curves are
  set in [Devicetree](dts/bindings/input/clockworkpi,uconsole-trackball.yaml).
- **Gamepad** toggles with Fn+G. The D-pad drives two axes. A, B, X, Y,
  Select, Start, L and R send buttons 1 through 8.

Press Fn+Esc to lock or unlock input. While locked, the keys and
trackball stop sending input and the backlight turns off.

The [keymap](config/uconsole_keyboard.keymap) defines the full layout.

## Backlight

Fn+Space cycles brightness. After five seconds with no key or trackball
activity, the backlight fades to off over two seconds. A key press or
trackball movement restores the chosen level at once. A held key keeps
the light on.

## License

[MIT](LICENSE)
