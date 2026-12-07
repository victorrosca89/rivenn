# RIVEN OS roadmap

This roadmap describes goals, not claims of completed functionality.

1. **Kernel foundations:** physical memory map, page allocator, virtual memory, panic path, serial diagnostics, interrupt descriptor table, APIC/PIC handling.
2. **Storage foundations:** block-device API, AHCI and NVMe drivers, USB mass storage, GPT and MBR parsers, filesystem interface, initial read-only filesystem, then safe read/write filesystem.
3. **Developer environment:** robust terminal line editor, file paths/directories, RIV language specification, runtime tests, Pascal toolchain integration.
4. **System model:** syscall ABI, scheduler, process/thread lifecycle, users, password hashing, permissions, service manager.
5. **Networking:** PCI enumeration, NIC drivers, Ethernet, ARP, IPv4/IPv6, UDP/TCP, DNS, SSH and server utilities.
6. **Installer:** disk inventory, explicit destructive-operation confirmation, partition layouts for BIOS/MBR and UEFI/GPT, filesystem creation, bootloader deployment, verification and recovery.
7. **Stability:** automated tests, QEMU matrix, hardware compatibility matrix, reproducible release builds, signed artifacts and documentation.
