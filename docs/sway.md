# Disable the touchscreen with Fn+Esc

The firmware sends USB F23 when the keyboard locks and F22 when it unlocks.

Run `swaymsg -t get_inputs` to find the keyboard and touchscreen identifiers.
Replace `KEYBOARD_ID` and `TOUCHSCREEN_ID` with those identifiers in the
Sway config. Sway uses XKB keycodes, which are Linux keycodes plus 8.

```sway
# F23 (XF86TouchpadOff)
bindcode --locked --input-device=KEYBOARD_ID 201 input "TOUCHSCREEN_ID" events disabled
# F22 (XF86TouchpadOn)
bindcode --locked --input-device=KEYBOARD_ID 200 input "TOUCHSCREEN_ID" events enabled
```

Run `swaymsg reload`. Press Fn+Esc once to disable the touchscreen and
again to enable it. The bindings also work while the Sway session is locked.

If you used the old bindings, change the disable keycode from 199 to 201.
Keep 200 for enable. If you still use 196 and 197, move both actions to
201 and 200. Fn+W and Fn+B use 196 and 197.
