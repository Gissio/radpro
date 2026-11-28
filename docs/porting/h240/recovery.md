# H240 factory recovery

Keep two matching 128 KiB captures of `0x08000000–0x0801ffff` from the
individual unit and record their SHA-256. Keep them on the host before
installing the partitioned Rad Pro build. Factory restoration rewrites
all 32 internal user flash pages and verifies the backup byte for byte.

For a complete Rad Pro image, connect USB power and hold the center
button to stop measurements. Run the host's `restore` action with the
exact installed image, its hash, the factory backup and a current 128 KiB
capture.
After an interrupted write, recovery requires the same powered SRAM
loader session, an idle error-free controller, and a fresh complete flash
capture. Reboot once the factory readback matches the backup.

Supervised restores with the earlier ten-page installer reproduced the
tested unit's factory flash and restarted its charge runtime. The host
tests cover the 32-page sequence and programming clock transition with
OpenOCD mocks. Recovery after power loss during a page write remains
unqualified.

[Restore commands](../../../tools/h240/flash-install.md) · [Programming preconditions](programming.md)
