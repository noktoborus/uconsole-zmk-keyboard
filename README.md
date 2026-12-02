# uConsole ZMK keyboard

ZMK firmware for the stock ClockworkPi uConsole keyboard with USB
keyboard, mouse and gamepad support.

## Build and flash

Run one command from the project directory.

- Podman Compose: `podman compose run --rm build`
- Docker Compose: `docker compose run --rm build`
- Nix: `nix develop --command ./scripts/build`
- west: `./scripts/build` in a prepared Zephyr build environment

The firmware is written to `build/zephyr/zmk.bin`. Flash it with the
keyboard in DFU mode.

```sh
dfu-util -w -d 1eaf:0003 -a 2 -D build/zephyr/zmk.bin -R
```

[MIT license](LICENSE)

## Documentation

- [Change the keymap](docs/keymap.md)
- [Add or remove layers](docs/layers.md)
- [Custom keymap layer example](docs/keymap-layer.md)
- [Recover the keyboard firmware](docs/unbrick.md)
- [Trackball acceleration](docs/trackball.md)
- [Change the trackball scroll key](docs/trackball-scroll.md)
- [Disable the touchscreen with Fn+Esc in Sway](docs/sway.md)
