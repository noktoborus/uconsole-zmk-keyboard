# uConsole ZMK keyboard

This project ports ZMK to the stock ClockworkPi uConsole keyboard.
The first target is a one-key USB HID build for the OLIMEXINO-STM32
reference board. Use it to measure memory. Flash a uConsole only with
a build for its own board target.

The uConsole schematic lists GD32F103Rx. Its STM32duino USB DFU
bootloader lists an application address of `0x08002000` on alternate
setting 2. The reference build uses that offset with 56 KiB of Flash
for the application and 20 KiB of RAM.

## Build the reference image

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
west build -b olimexino_stm32 zmk/app -- -DZMK_CONFIG="$repo_dir/config"
```

The build prints the Flash and RAM sizes. The reference image uses
about 34 KiB of Flash and 9 KiB of RAM.

## Firmware behavior to carry over

| Area | Current behavior | ZMK work |
|---|---|---|
| Keyboard | Diode matrix and direct GPIO keys. Fn layers, transparent modifiers, and Shift + Volume Down sends Volume Up. | Define the board pins and physical layout. Use ZMK layers and a modifier-dependent binding. Check key press order in Fn combinations. |
| Trackball | Four Hall inputs. Interrupts queue steps. The firmware applies acceleration and inertia, with precision and cursor or scroll modes. Fn or Select can scroll. | Add a Zephyr input driver for the four signals. Use ZMK input processors for scroll and scaling. Port acceleration and inertia if testing shows they are needed. |
| Backlight | PWM on PA8, ten levels and off, idle fades, and optional boost while a key is held. | Start with PWM and level changes. Add effects driven by keyboard and trackball activity. |
| Lock | Fn + Esc suppresses keys and pointer input and turns off the backlight. Fn + Esc unlocks it. | Implement a lock that keeps its unlock binding active. |
| Gamepad | Fn + G toggles a layer with D-pad axes and joystick buttons. | Add a USB HID gamepad report if gamepad support is needed. A keymap layer can select the mode. |
| Host settings | VIA changes bindings and macros and saves trackball and backlight settings. A host command controls the backlight. | Measure Studio for key bindings. Custom settings and host backlight control need their own interface. |
| Bootloader | Fn + Fn enters STM32duino DFU. | Verify entry from the firmware and recovery with the stock loader. |

Build the board target before porting the optional functions. Verify USB
HID, the full key matrix, and return to the previous firmware. Then add
trackball movement, scroll, and backlight control. Measure memory again
with the drivers enabled.
