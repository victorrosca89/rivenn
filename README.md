# RIVEN OS

**Independent. Text-only. Server-focused.**

RIVEN OS is an experimental, independent operating-system project for `x86_64`. It is written primarily in C, boots through the Limine boot protocol, and presents a keyboard-driven text console rendered into a framebuffer. There is no desktop environment, wallpaper, dock, or graphical window system.

> **Development status:** experimental prototype. This repository is a foundation for development, not a production-ready server operating system. Features marked planned or unavailable below are not implemented.

![RIVEN OS](docs/assets/riven-banner.svg)

## Project targets

| Area | Target / current state |
|---|---|
| Architecture | x86_64 (Intel and AMD) |
| Kernel | C, freestanding |
| Boot protocol | Limine |
| Firmware | Legacy BIOS and UEFI boot paths in the Limine ISO build |
| Partitioning | MBR and GPT are future installation targets; no disk installer yet |
| Interface | Text-only framebuffer console with color palette |
| Input | Initial PS/2 keyboard polling; US QWERTY mapping |
| Applications | `.riv` scripts interpreted by the built-in prototype runtime |
| Editor | Minimal in-kernel text editor; RAM-backed files only |
| Storage | Volatile in-memory file table; data is lost at reboot |
| License | MIT for RIVEN-authored files; third-party components retain their own licenses |

## Visual identity

The console uses a dark navy background with teal, violet, blue, green, amber, and red status colors. The shell prompt is:

```text
Riven@admin -$_
```

The console is rendered in the Limine-provided framebuffer. It is not VGA text mode and does not imply a graphical desktop.

## Current prototype features

- Limine-based x86_64 entry point and framebuffer request.
- Text console with colored status/output lines.
- Initial PS/2 controller polling and US keyboard scancode map, including basic alphabetic Shift handling.
- Shell commands: `help`, `about`, `ver`, `clear`, `ls`, `cat`, `touch`, `edit`, `run`, `compile`, `whoami`, `install.riv --true`, `reboot`, and `halt`.
- Small `.riv` interpreter supporting `print`, `clear`, `help`, `version`, and `halt` statements.
- Small RAM file table used by the editor and `.riv` runtime.
- Safe installer preview: it explicitly does not write to disks.

### Example `.riv` application

```text
# hello.riv
print RIVEN OS
print Welcome to RIVEN!
print This is my first application.
```

Create it in the running prototype with `edit hello.riv`, type the lines, press `Ctrl+S`, then `Esc`, and execute `run hello.riv`. The bootstrap Pascal translator accepts only a very small subset: `program ...;`, `begin`, literal `writeln('text');`, and `end.`. Use `compile hello.pas`, then `run hello.riv`.

## Known limitations

The following are **not implemented** in this prototype:

- Persistent filesystem, disk reads/writes, partition discovery, MBR/GPT installation, or mounting.
- SATA/AHCI, NVMe, USB mass storage, USB HID/xHCI, or removable-media drivers.
- Ethernet, network stack, TCP/IP, SSH, or remote administration.
- Process scheduling, threads, user/kernel isolation, virtual memory management, and permissions.
- Full user management, password hashing, service manager, and system-call ABI.
- Full-screen editor navigation, cursor movement, syntax highlighting, search/replace, and robust Unicode support.
- Complete Pascal compiler. `compile` is only a bootstrap translator for a narrow subset of literal `writeln('text')` statements; it does not emit native machine code and is not a full Pascal implementation.
- Production installer. `install.riv --true` only displays a safety notice and does not alter storage.

The keyboard path currently targets the legacy PS/2 controller. Some modern systems do not expose PS/2 emulation, and USB keyboards are not yet supported by a native USB HID driver.

## Build on GitHub

1. Create a GitHub repository and push the contents of this directory to its root.
2. Open **Actions** and run **Build RIVEN OS ISO**, or push to `main` / `master`.
3. Download the `RIVEN-OS-ISO` artifact from the successful workflow run.

The workflow fetches the upstream Limine C template, inserts the RIVEN kernel source and configuration, builds the bootable ISO, and uploads it as a workflow artifact. The first GitHub Actions run is the authoritative full-build check. A local freestanding C syntax check passed against a minimal Limine API stub; the full ISO build and physical hardware boot have not been verified here.

### Firmware and USB media

The Limine ISO is intended to include both Legacy BIOS and UEFI boot paths. For Legacy BIOS USB media, select an MBR/BIOS-compatible write mode in your imaging tool where applicable. For UEFI, boot the UEFI entry and use a FAT-readable EFI system partition as required by the firmware/imaging workflow.

**Important:** booting an ISO on BIOS/UEFI is not the same as installing RIVEN to an MBR or GPT disk. RIVEN does not yet partition, format, or install itself onto disks. Do not use this prototype on important hardware or data.

## Development roadmap

| Milestone | Goal | Status |
|---|---|---|
| v0.1 | First boot prototype | Historical plan |
| v0.2 | Framebuffer console | Historical plan |
| v0.3 | Text shell and `.riv` runtime | Prototype source supplied |
| v0.4 | Better shell, editor foundation, Pascal bootstrap research | In progress; no full Pascal compiler |
| v0.5 | Memory manager, block-device layer, persistent filesystem | Planned |
| v0.6 | Users, credentials, permissions | Planned |
| v0.7 | Processes, threads, service management | Planned |
| v0.8 | Networking and server tools | Planned |
| v1.0 | Stable release | Planned |

The recommended engineering order is memory management, block-device abstraction, persistent filesystem, then process and security foundations. Installer and server features depend on those layers.

## Repository layout

```text
RIVEN-OS/
├── .github/workflows/build.yml
├── docs/
│   ├── ARCHITECTURE.md
│   ├── ROADMAP.md
│   └── assets/riven-banner.svg
├── examples/hello.riv
├── kernel/src/
│   ├── main.c
│   └── font.h
├── tools/build_font.py
├── limine.conf
├── LICENSE
└── README.md
```

## Contributing

Please keep the distinction between implemented, experimental, and planned features explicit. Kernel changes should be small, reviewable, and accompanied by build validation. Never add disk-writing behavior to the installer until block-device, partition, filesystem, confirmation, and recovery paths have been tested independently.

## License

RIVEN-authored code is provided under the MIT License. Limine and other upstream components remain under their respective licenses.
