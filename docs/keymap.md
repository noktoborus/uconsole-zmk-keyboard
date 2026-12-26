# Change the keymap

Edit [uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap).
Use the [diagram in the README](../README.md#default-keymap) to find
zero-based positions. Keep 74 bindings in each layer. Each action and
its arguments count as one binding. Use `&kp` for a key or media action
and `&trans` to pass the key to a lower active layer.
Use `&none` to block the key on this layer.
Use `&tb LCLK`, `&tb RCLK` and `&tb MCLK` for the trackball buttons.

## Add a custom layer

This diff appends `custom` as layer 4. Fn+Q toggles it, and W sends F13
while it is active.

```diff
--- a/config/uconsole_keyboard.keymap
+++ b/config/uconsole_keyboard.keymap
@@ -103,7 +103,7 @@
                 &kp PRINTSCREEN  &kp PAUSE_BREAK  &kp C_MUTE  &kp F16  &kp F17  &kp F15
                 &kp F11  &kp F12  &kp F13  &kp F20  &kp F1  &kp F2
                 &kp F3  &kp F4  &kp F5  &kp F6  &kp F7  &kp F8
-                &kp F9  &kp F10  &kp DEL  &kp CAPS  &none  &kp F18
+                &kp F9  &kp F10  &kp DEL  &kp CAPS  &tog 4  &kp F18
                 &none  &none  &none  &none  &kp PG_UP  &kp INS
                 &none  &none  &none  &none  &none  &none
                 &none  &none  &kp HOME  &kp END  &kp PG_DN  &none
@@ -149,5 +149,23 @@
                 &trans  &trans
             >;
         };
+
+        custom {
+            bindings = <
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &kp F13
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans  &trans  &trans  &trans  &trans
+                &trans  &trans
+            >;
+        };
     };
 };
```

Keep Q and both Fn positions transparent in `custom` so Fn+Q can also
turn it off.

To include the new layer in the diagram, append `("custom", "Custom")`
to `LAYERS` in [draw-keymap](../scripts/draw-keymap). Keep the entries in
keymap order. Then [regenerate the diagram](../README.md#default-keymap).

[Rebuild and flash](../README.md#build-and-flash). Test by pressing Fn+Q, releasing Fn,
and pressing W. Toggle again to restore the usual W binding.

To activate the layer only while Fn+Q is held, use `&mo 4` in place of
`&tog 4`. If you already have custom layers, use the number of the new
layer. See [Add or remove layers](layers.md).
