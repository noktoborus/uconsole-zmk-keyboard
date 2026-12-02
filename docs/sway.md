# Disable the touchscreen with Fn+Esc

The firmware sends USB F18 when the keyboard locks and F19 when it unlocks.

Run `swaymsg -t get_inputs` to find the keyboard and touchscreen identifiers.
Replace `KEYBOARD_ID` and `TOUCHSCREEN_ID` with those identifiers in the
Sway config. Sway uses XKB keycodes, which are Linux keycodes plus 8.

```sway
# F18
bindcode --locked --input-device=KEYBOARD_ID 196 input "TOUCHSCREEN_ID" events disabled
# F19
bindcode --locked --input-device=KEYBOARD_ID 197 input "TOUCHSCREEN_ID" events enabled
```

Run `swaymsg reload`. Press Fn+Esc once to disable the touchscreen and
again to enable it. The bindings also work while the Sway session is locked.
