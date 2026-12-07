# RIVEN OS architecture

## Boot path

Firmware (Legacy BIOS or UEFI) loads the Limine bootloader. Limine loads the freestanding x86_64 kernel and provides boot information, including the framebuffer response. The kernel initializes its console and enters the polling shell loop.

## Console path

The console is text-only at the user interface level. Glyphs are rasterized into the framebuffer; no desktop compositor or window manager exists. Output lines carry a palette color (foreground) and are redrawn by the console renderer.

## Input path

The current prototype polls the legacy PS/2 controller ports and translates a limited set of US QWERTY scancodes. This is a bring-up implementation, not a general keyboard subsystem. USB HID, xHCI, interrupt-driven input, layouts, and key repeat remain future work.

## Applications

`.riv` files are plain text stored in a fixed-size RAM file table. The built-in interpreter processes one statement per line. Supported statements are `print TEXT`, `clear`, `help`, `version`, and `halt`; lines beginning with `#` are comments. The runtime is intentionally small and is not a bytecode VM or a secure sandbox yet.

## Storage boundary

The current file table is volatile kernel memory. `touch`, `edit`, `ls`, `cat`, and `run` operate only on that table. No block device is discovered and no disk write is performed. Persistent storage requires a block-device interface, drivers, partition parsing, filesystem implementation, cache and flush semantics, and recovery/error handling.

## Security boundary

There is no user/kernel separation, process isolation, permission model, credential database, or cryptographic password storage yet. The displayed `admin` prompt is an identity label for the prototype, not an authenticated account.
