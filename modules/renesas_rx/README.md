# Renesas RX drivers

Drivers for the EK-RX74N that Zephyr v4.5.0 (the revision this repo pins) doesn't have, as a Zephyr
module. The app's `CMakeLists.txt` adds it with `ZEPHYR_EXTRA_MODULES`, for every board. A driver is
built only when the devicetree enables its hardware, so other boards get nothing from it.

| Driver | Kconfig | Devicetree | Upstream |
|---|---|---|---|

When Zephyr is upgraded, remove each driver that Zephyr then has. A binding defined twice stops the
build (`both ... and ... have 'compatible: ...'`), and so does a function defined twice at link time.
