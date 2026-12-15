# XPT2046 touch driver

Zephyr v4.5.0's XPT2046 driver (`drivers/input/input_xpt2046.c`), changed to read the position
periodically while the panel is pressed. Zephyr's driver reads it only on the pen interrupt's
falling edge, and that edge comes only when the panel is first pressed: during a drag the position
updates in jumps, hundreds of milliseconds apart. The app's `CMakeLists.txt` adds this module with
`ZEPHYR_EXTRA_MODULES`; the driver is built only when the devicetree has an enabled
`xptek,xpt2046-polling` node.

The node takes the properties of Zephyr's `xptek,xpt2046` binding, plus `poll-period-ms` (default
10), the interval between readings while pressed. A compatible of its own keeps Zephyr's driver out
of the build: Zephyr refuses two bindings with the same compatible.

Meant for upstream (`drivers: input: xpt2046`), with the `xptek,xpt2046` compatible kept.
