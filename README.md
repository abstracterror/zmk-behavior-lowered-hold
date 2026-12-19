# Lowered hold

This is a [ZMK module][zmk-modules] that adds a `lowered-hold` behaviour to
ZMK.

When the behaviour is pressed, it both presses a specified keycode (typically,
a modifier), and *deactivates* a layer. When the behaviour is released, the
keycode is released, and the layer is reactivated again.

This might be useful in the case where you have a layer for typing in an
alternative alphabet (e.g. using [behavior-unicode][zmk-unicode]), and you
would like it to have home-row mods that you can use to trigger keyboard
shortcuts using the keycodes *from your base layer*.

## Building

When using GitHub Actions to build ZMK, the module is included in your build by
adding it to the `west.xml` in your `zmk-config`'s `config` directory. To do
this you would add an entry to both the `remotes` and `projects`:

```yml
manifest:
  remotes:
    - name: zmkfirmware
      url-base: https://github.com/zmkfirmware
    - name: abstracterror
      url-base: https://github.com/abstracterror
  projects:
    - name: zmk
      remote: zmkfirmware
      revision: v0.3
      import: app/west.yml
    - name: zmk-behavior-lowered-hold
      remote: abstracterror
      revision: main

  self:
    path: config
```

## Usage

### 1. Include the behaviour in your keymap

```c
#include <behaviors/lowered_hold.dtsi>
```

### 2. Add `&lh` bindings to your layers

For example,

```c
/ {
    keymap {
        compatible = "zmk,keymap";

        default_layer {
            bindings = < ... >;
        };
        ...
        some_layer {
            bindings = <
                ...
                &lh LCTRL   // Holds LCTRL and temporarily deactivates
                            // some_layer when held.
                ...
            >;
        };
    };
};
```

The intended use of the new behaviour, however, is in the 'hold' binding of a
[hold-tap][hold-tap]. For example:

```c
/ {
    behaviors {
        lmt: lowered_mod_tap {
            compatible = "zmk,behavior-hold-tap";
            #binding-cells = <2>;
            flavor = "hold-preferred";
            tapping-term-ms = <200>;
            bindings = <&lh>, <&kp>;
        };
    };

    keymap {
        ...
        some_layer {
            bindings = <
                ...
                &lmt LCTRL X    // Sends 'X' when tapped; holds LCTRL and
                                // temporarily deactivates a layer when held.
                ...
            >;
        };
    };
};
```

Unfortunately since in this case the lowered hold does not appear *directly*
within a layer's `bindings`, it does not know which layer it belongs to. In
this situation it will by default deactivate the *highest* active layer,
whatever that happens to be. Alternatively, you can explicitly specify the
layer to deactivate by setting the `layer` property of the behaviour:

```c
&lh {
    layer = <1>;    // &lh deactivates layer 1 when held
};
```

[zmk-modules]: https://zmk.dev/docs/features/modules "Modules"
[zmk-unicode]: https://github.com/urob/zmk-unicode "ZMK-UNICODE"
[hold-tap]: https://zmk.dev/docs/keymaps/behaviors/hold-tap "Hold-Tap Behavior"
