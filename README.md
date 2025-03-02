# USB Keyboard Bridge

Simple USB keyboard bridge. Works as a pass-through device between a keyboard and PC, running on [nanoCH32V203](https://github.com/wuxx/nanoCH32V203) and [nanoCH32V305](https://github.com/wuxx/nanoCH32V305) RISC-V dual USB MCU boards.

# Building

Get [riscv-none-elf-gcc-xpack](https://github.com/xpack-dev-tools/riscv-none-elf-gcc-xpack/releases/) toolchain, unpack it and temporarily add to PATH.

Clone current repository:

    git clone https://gitlab.com/lykt/kite.git

Either checkout ch32v203 or ch32v305 branch depending on target MCU

    git checkout ch32v305

or if you plan to run kite in reverse mode (not applicable to CH32V203 boards) checkout ch32rv305 branch

    git checkout ch32rv305

Compile firmware:

    make

# Flashing

After building firmware you should get kite.bin file in build folder.

Flash it to MCU board. Connect PC to board using USB cable.

First enter bootloader mode. Hold BOOT button, press and release RST button and then release BOOT button.

Then flash firmware, for example using [wchisp](https://github.com/ch32-rs/wchisp) tool

    wchisp flash ./build/kite.bin

# Connecting

Once firmware is flashed, connect keyboard to USB1 port and PC to USB2 port.

Or if kite was compiled to run in reverse mode connect keyboard to USB2-HS port and PC to USB1-FS port.

This firmware acts as a simple pass-through bridge. All keyboard input is passed directly to the PC without modification.
