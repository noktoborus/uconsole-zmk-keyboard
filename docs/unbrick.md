# Recover the uConsole keyboard

Use an external keyboard or SSH while recovering the built-in keyboard.
Choose a method based on whether the USB DFU bootloader still responds.

## Recover through USB DFU

While ZMK is running, hold one Fn and press the other to reboot the
keyboard. Maple briefly opens its normal DFU window after the reboot.
Start the USB flashing command before pressing the keys so it can
catch that window.

If the keyboard appears as `1eaf:0003`, the Maple bootloader is running.
If it fails to appear, the original QMK guide shows how to connect the
keyboard module over micro-USB and briefly bridge the `S1` contacts to
enter DFU. Check the guide for the location of the contacts on the PCB.
[Original j1n6/qmk-uconsole recovery guide](https://github.com/j1n6/qmk-uconsole#-recovery-unbricking-your-keyboard)

Once the keyboard appears in DFU, flash ZMK with the
[normal USB procedure](../README.md#build-and-flash). The command writes
`zmk.bin` to the application area at `0x08002000`.

## Restore the bootloader through UART

If Maple is damaged, use the factory STM32 bootloader over UART.
ClockworkPi documents the switch and connector pinout for this method.
[ClockworkPi UART recovery guide](https://github.com/clockworkpi/uConsole/wiki/How-to-use-keyboard-UART-port-to-flash-firmware)

1. With the keyboard module powered off, set switch 1 to `ON`.
2. Connect a 3.3 V USB–UART adapter. Keyboard pin 3 is TX (`PA9`) and
   connects to the adapter RX. Pin 4 is RX (`PA10`) and connects to the
   adapter TX. Connect the grounds and power up the module.
3. Use `stm32flash` to write and verify the factory image. Replace
   `/dev/ttyUSB0` with the adapter's device path.

   ```sh
   sudo stm32flash -w uconsole.kbd.0.4_48mhz.bin -v -S 0x08000000 /dev/ttyUSB0
   ```

4. Power off the module, set switch 1 to `OFF`, and power it back on.
   Once USB DFU works again, use the normal USB procedure to install ZMK.

The UART command uses the [factory ClockworkPi image](https://github.com/clockworkpi/uConsole/tree/master/Bin)
at `0x08000000`. Write `zmk.bin` to the application area at `0x08002000`
using the USB procedure above.
