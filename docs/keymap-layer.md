# Add a custom keymap layer

In [uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap), this
example makes Fn+Q toggle a layer where the W key sends F13.

## Add the layer

Paste this block inside `keymap`, after the closing `};` of
`gamepad_layer: gamepad` and before the closing `};` of `keymap`.
The stock layers are Base (0), Fn (1), and Gamepad (2), so this layer
will be number 3.

```dts
custom {
    bindings = <
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &kp F13
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans  &trans  &trans  &trans  &trans
        &trans  &trans
    >;
};
```

All 74 positions follow the order in Base. W is position 35, counting
from zero. The other positions use `&trans` so lower active layers
handle them.

## Add the switch

In `fn_layer: fn`, find the line that starts with `&kp F9`. Replace
that line with this one.

```dts
&kp F9  &kp F10  &kp DEL  &kp CAPS  &tog 3  &trans
```

The fifth binding on that line is the Q position. Keep Q and both Fn
positions transparent in `custom` so Fn+Q can also turn it off.

[Rebuild and flash](../README.md#build-and-flash). Press Fn+Q, then
release Fn and press W to send F13. Press Fn+Q again and W sends its
usual key.

To activate the layer only while Fn+Q is held, use `&mo 3` in place of
`&tog 3`. If you already have custom layers, use the number of the new
layer. See [Add or remove layers](layers.md).
