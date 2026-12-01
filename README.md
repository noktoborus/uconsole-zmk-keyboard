# uConsole ZMK keyboard

This project ports ZMK to the stock ClockworkPi uConsole keyboard.
The `uconsole_keyboard` target has the full base and Fn layers,
trackball motion and scroll, and PWM backlight. The
`olimexino_stm32` target remains a memory reference.

The uConsole schematic lists GD32F103Rx. The board target uses
Zephyr's STM32F103 drivers for the common peripherals. Its memory map
allows 56 KiB of Flash for the application and 20 KiB of RAM.
The stock STM32duino USB DFU bootloader uses `0x08002000` on
alternate setting 2.

## Build

Enter the Nix dev shell. Set up a west workspace in a separate directory
using this repository as the manifest repository.

```sh
nix develop
repo_dir="$PWD"
west_dir="$(mktemp -d)"
cd "$west_dir"
west init -m "$repo_dir" --mr main .
west update
export ZEPHYR_TOOLCHAIN_VARIANT=cross-compile
export CROSS_COMPILE="$(command -v arm-none-eabi-gcc | sed 's/gcc$//')"
west build -b uconsole_keyboard zmk/app -- \
  -DZMK_CONFIG="$repo_dir/config" -DZMK_EXTRA_MODULES="$repo_dir"
```

The build produces `build/zephyr/zmk.bin`. Confirm the application
address in `build/zephyr/zmk.map` before using DFU alt 2.

## Hardware checks

Keep a working QMK image and an external input method at hand.
Start DFU from the currently installed firmware once the command
is waiting for the keyboard.

```sh
dfu-util -w -d 1eaf:0003 -a 2 -D build/zephyr/zmk.bin -R
```

Check USB enumeration and all keys, including both Fn keys. Check that the
trackball moves in the expected directions, that Fn and Select scroll,
and that Fn + Space cycles brightness. Check cold boot, suspend and
resume, Fn + Fn reset into DFU, and recovery to QMK.

## Work after the base build

- Compare trackball response with QMK. Add acceleration and inertia
  if needed.
- Restore lock, idle fades, and key press boost as needed.
- Check whether there is room for Studio and its settings partition.
  Host control of the trackball and backlight needs its own interface.
- Add a USB HID gamepad report if the gamepad layer is needed.
