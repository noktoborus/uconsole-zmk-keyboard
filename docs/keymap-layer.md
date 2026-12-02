# Add a custom keymap layer

In [uconsole_keyboard.keymap](../config/uconsole_keyboard.keymap), this
example makes Fn+Q toggle a layer where the W key sends F13.

## Example diff

The stock layers are Base (0), Fn (1), and Gamepad (2). The diff adds
`custom` as layer 3 and sets the Q position in Fn to `&tog 3`.

```diff
--- a/config/uconsole_keyboard.keymap
+++ b/config/uconsole_keyboard.keymap
@@ -96,7 +96,7 @@
                 &kp PRINTSCREEN  &kp PAUSE_BREAK  &kp C_MUTE  &kp F16  &kp F17  &trans
                 &kp F11  &kp F12  &trans  &trans  &kp F1  &kp F2
                 &kp F3  &kp F4  &kp F5  &kp F6  &kp F7  &kp F8
-                &kp F9  &kp F10  &kp DEL  &kp CAPS  &trans  &trans
+                &kp F9  &kp F10  &kp DEL  &kp CAPS  &tog 3  &trans
                 &trans  &trans  &trans  &trans  &kp PG_UP  &kp INS
                 &trans  &trans  &trans  &trans  &trans  &trans
                 &trans  &trans  &kp HOME  &kp END  &kp PG_DN  &trans
@@ -124,5 +124,23 @@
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

The new layer has 74 bindings in Base order. W is position 35, counting
from zero. Keep Q and both Fn positions transparent in `custom` so
Fn+Q can also turn it off.

[Rebuild and flash](../README.md#build-and-flash). Press Fn+Q, then
release Fn and press W to send F13. Press Fn+Q again and W sends its
usual key.

To activate the layer only while Fn+Q is held, use `&mo 3` in place of
`&tog 3`. If you already have custom layers, use the number of the new
layer. See [Add or remove layers](layers.md).
