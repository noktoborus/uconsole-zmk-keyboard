# Trackball scrolling and the Mouse key

The trackball scrolls vertically and horizontally when Mouse or Fn is active.
Hold Select in Base to use [Mouse](../README.md#mouse-layer) temporarily.
Pressing Fn first makes Select send Print Screen instead.

The board DTS sets `scroll-counts-per-step` to `<1>`. Increase it to
require more motion counts for one wheel step. Each axis accumulates
its own counts. Normal scrolling uses the same acceleration and glide
as the cursor. Trackball Raw uses sensor counts directly. Changing the Mouse layer
clears pending motion and glide.

To move the temporary Mouse key, swap `&mo 3` with another binding in
the Base layer of [uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap).
Select+Start still uses the physical Select and Start positions to toggle
Gamepad.

Rebuild and flash. See the [build instructions](../README.md#build-and-flash).
