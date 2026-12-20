# Trackball acceleration

Set `mode-order` in the board's [trackball node](../boards/clockworkpi/uconsole_keyboard/uconsole_keyboard.dts).
Outside Mouse, Fn + middle click switches between the two trackball modes. The saved mode
takes priority over the first entry, even after you change the order.

| Setting | With no saved mode |
| --- | --- |
| `mode-order = "accelerated", "raw";` | Start with acceleration (default). |
| `mode-order = "raw", "accelerated";` | Start in Raw. |

Use `mode-order = "raw";` or `mode-order = "accelerated";` to force one
mode. This leaves the Keyboard Raw switch available in Mouse. A build with both modes can
still restore the previous choice.

The firmware measures the time between sensor ticks on each moving axis.
It uses the shorter interval for both axes so diagonal motion keeps its
direction. It smooths the interval and lowers the gain faster when the
ball slows down than it raises the gain when the ball speeds up.

| Filtered interval (ms) | HID motion counts per sensor tick |
| ---: | ---: |
| 4 or less | 32 |
| 6 | 21 |
| 8 | 14 |
| 12 | 8 |
| 16 | 6 |
| 20 | 5 |
| 28 | 4 |
| 40 or more | 3 |

Between these points, the firmware interpolates the gain linearly and
rounds it to a whole number. After 40 ms without a tick, the next motion
report starts at the slow end of the curve. A fast flick can also add a
short glide after the ball stops. The same curve and glide apply to the
cursor and scrolling. Trackball Raw uses sensor counts directly and
turns off acceleration and glide.

To tune the curve, edit `acceleration-curve` in the board's
[`trackball` node](../boards/clockworkpi/uconsole_keyboard/uconsole_keyboard.dts).
List at least two pairs of interval and gain. Intervals must increase and
gains can stay the same or fall. Lower a gain to reduce cursor travel at
that speed. Rebuild and flash the firmware after editing. The
[Devicetree binding](../dts/bindings/input/clockworkpi,uconsole-trackball.yaml)
describes the units and constraints for each property.
