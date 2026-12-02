# Add or remove layers

Edit the `keymap` node in
[uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap). Layer
numbers start at 0 and follow the order of the nodes in that block.

| Number | Layer |
| --- | --- |
| 0 | Base |
| 1 | Fn |
| 2 | Scroll |
| 3 | Precision |
| 4 | Gamepad |

## Add a layer

1. Copy the Scroll layer's node to the end of `keymap`, after Gamepad.
   Remove the copied `scroll_layer:` label and rename the new node
   `custom`. It will be layer 5. Its 74 transparent bindings let lower
   active layers handle every key.
2. Change the bindings you want in `custom`. For example, set the
   position for `W` to `&kp F13`. Use the
   [keymap guide](keymap.md) to find positions.
3. In the Fn layer, change the binding at the `Q` position from
   `&trans` to `&tog 5`. Fn+Q now switches the new layer on or off.
   Keep the `Q` and both Fn positions transparent in `custom` so you
   can reach that switch while the layer is active.
4. Rebuild and flash. See the [build commands](../README.md).

Use `&mo 5` instead of `&tog 5` to make the new layer active only while
the assigned key is held.

## Remove a layer

1. Remove or replace the bindings that activate the layer. In the
   example above, restore `&trans` at the `Q` position in the Fn layer.
2. Delete the `custom` node from `keymap`.
3. If any layer followed the deleted node, update the numbers that
   target those later layers. Check `&mo`, `&tog`, any layer changes in
   macros, and the `layers` properties in `trackball_listener`.
4. Rebuild and flash.

The example removes the last custom layer, so the built-in layer
numbers stay the same. Removing a built-in layer is a firmware change.
Keep Base as layer 0. Check the Fn and Select bindings, the trackball
processors, and the driver references to `fn_layer`, `scroll_layer`,
`precision_layer` and `gamepad_layer` before deleting any of them.
