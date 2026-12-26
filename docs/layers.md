# Add or remove layers

Edit the `keymap` node in
[uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap). Layer
numbers start at 0 and follow the order of the nodes in that block.

| Number | Layer |
| --- | --- |
| 0 | Base |
| 1 | Fn |
| 2 | Gamepad |
| 3 | Mouse |

See the [example diff](keymap.md#add-a-custom-layer) to add a layer.

## Mode changes

Normal uses the Base layer. Hold Select in Normal for temporary Mouse
control. Release it to return to Normal.

Mouse turns the trackball into a scroll wheel. The arrows move the pointer
or scroll while Fn is held. All other keys keep their Base and Fn bindings.
Fn + trackball click changes the
[Raw setting](../README.md#mouse-layer) for the arrows in Mouse.

| Current mode | All four arrows | Fn + G | After reboot |
| --- | --- | --- | --- |
| Normal | Mouse | Gamepad | Normal |
| Mouse | Normal | Gamepad | Normal |
| Gamepad | Gamepad | Normal | Gamepad |

Fn + G uses `&tog 2` on the Fn layer. Keep G and both Fn keys transparent
on Gamepad and Mouse so the shortcut works in both modes. Keep Select
and Start bound to `&gp GP_SELECT` and `&gp GP_START` on Gamepad.

See [key combinations](../README.md#key-combinations) for timing and
which settings survive a reboot.

## Remove a layer

1. Remove or replace the bindings that activate the layer. In the
   example above, restore `&none` at the `Q` position in the Fn layer.
2. Delete the `custom` node from `keymap`.
3. If any layer followed the deleted node, update the numbers that
   target those later layers. Check `&mo`, `&tog`, any layer changes in
   macros and combos. Update combo `layers` lists too.
4. Rebuild and flash.

The example removes the last custom layer, so the built-in layer
numbers stay the same. Removing a built-in layer is a firmware change.
Keep Base as layer 0. Check the driver references to `fn_layer`,
`gamepad_layer` and `mouse_layer` before deleting those layers.
