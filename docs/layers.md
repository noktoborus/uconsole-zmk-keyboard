# Add or remove layers

Edit the `keymap` node in
[uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap). Layer
numbers start at 0 and follow the order of the nodes in that block.

| Number | Layer |
| --- | --- |
| 0 | Base |
| 1 | Fn |
| 2 | Gamepad |

See the [example diff](keymap.md#add-a-custom-layer) to add a layer.

## Remove a layer

1. Remove or replace the bindings that activate the layer. In the
   example above, restore `&trans` at the `Q` position in the Fn layer.
2. Delete the `custom` node from `keymap`.
3. If any layer followed the deleted node, update the numbers that
   target those later layers. Check `&mo`, `&tog`, any layer changes in
   macros and combos.
4. Rebuild and flash.

The example removes the last custom layer, so the built-in layer
numbers stay the same. Removing a built-in layer is a firmware change.
Keep Base as layer 0. Check the driver references to `fn_layer` and
`gamepad_layer` before deleting those layers.
