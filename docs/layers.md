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
control. Release it to return to Normal. The table shows mode changes
with Select released before each combo.

Mouse turns the trackball into a scroll wheel. The arrows move the pointer
or scroll while Fn is held. All other keys keep their Base and Fn bindings.
Fn + trackball click changes the
[Raw setting](../README.md#mouse-layer) for the arrows in Mouse.

| Current mode | All four arrows | Select + Start | After reboot |
| --- | --- | --- | --- |
| Normal | Mouse | Gamepad | Normal |
| Mouse | Normal | Gamepad | Normal |
| Gamepad | Gamepad | Normal | Gamepad |

Press the keys of a combo within 50 ms. In Gamepad the arrows stay
gamepad controls. Wait a second after switching Gamepad on or off
for the keyboard to save the change.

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
