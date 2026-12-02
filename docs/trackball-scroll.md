# Change the trackball scroll key

In Base, hold Select and move the trackball to scroll vertically or
horizontally. Select also sends the usual Select key. Holding Fn also
lets you scroll.

The board DTS sets `scroll-counts-per-step` to `<1>`. Increase it to
require more motion counts for one wheel step. Each axis accumulates
its own counts. Normal scrolling uses the same acceleration and glide
as the cursor. Trackball Raw uses sensor counts directly. Releasing
the scroll key cancels glide when scrolling ends.

Edit [uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap) to
choose another key. Use the Base layer to find its position.

- To use the new key only for scrolling, assign it `&scroll_hold`.
  Restore `&kp K_SELECT` at the Select position.
- To keep the new key's normal action, copy the `select_scroll` macro
  under `behaviors`. Rename the copy and replace both `K_SELECT`
  entries with the keycode you want. Assign the copy at the new
  position and restore `&kp K_SELECT` at the Select position.

For example, to keep Left Shift as a modifier while it enables
scrolling, use this macro and bind `&shift_scroll` at the Left Shift
position in Base.

```dts
shift_scroll: shift-scroll {
    compatible = "zmk,behavior-macro";
    #binding-cells = <0>;
    wait-ms = <0>;
    tap-ms = <0>;
    bindings = <&macro_press &scroll_hold &kp LSHIFT>,
               <&macro_pause_for_release>,
               <&macro_release &kp LSHIFT &scroll_hold>;
};
```

Some apps treat Shift plus vertical wheel motion as horizontal scroll.
Use `&scroll_hold` alone if you want to avoid sending Shift.

Select+Start uses the physical Select and Start positions to toggle
Gamepad. Moving the scroll binding leaves those positions in the combo.

Rebuild and flash. See the [build instructions](../README.md#build-and-flash).
