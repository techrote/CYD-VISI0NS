# COM28 board identity probe

Date: 2026-11-30 (Europe/London)

## Target binding

The owner designated the freshly connected CYD as **COM28**. Windows reported
`USB-SERIAL CH340 (COM28)`, USB VID/PID `1A86:7523`. The machine also has
other serial devices, including other CH340 ports; no identification command
was sent to them. Only COM28 was opened by esptool.

The first esptool connection found the device in normal SPI flash boot mode
(`0x13`) and did not enter the download loader. The owner held BOOT and tapped
reset. The read-only probe then connected without resetting the chip.

## Read-only result

Tool: esptool 5.6.0, Python 3.12.

```text
Chip type:          ESP32-D0WD-V3 (revision v3.1)
Features:           Wi-Fi, BT, Dual Core + LP Core, 240MHz, Vref calibration in eFuse, Coding Scheme None
Crystal frequency:  40MHz
Flash size:         4MB
Flash manufacturer: c8
Flash device:       4016
Flash voltage:      3.3V
```

The esptool output's MAC address is deliberately redacted here. `chip-id` and
`flash-id` read eFuse/JEDEC identification only; no flash contents were read,
erased, or written. The chip family/revision, two-core feature, clock, and
flash size bind the COM28 target to a classic ESP32 CYD rather than an S3.

The `flash-id` call emitted a crystal-normalization warning after the stub had
started, reporting 48 MHz while the ROM chip information reported 40 MHz. The
JEDEC flash ID and 4 MB size read completed. The firmware's independent
runtime report should be used to corroborate clock and memory configuration.

