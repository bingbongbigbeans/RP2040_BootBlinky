# RP2040 Boot Sector Multicore Blinkies (with additional GDB support)
This repo is a collection of 3 blinky programs on the RP2040 microcontroller, specifically designed with the Pi Pico board in mind. All three programs fit within the boot sector of the RP2040 (256 Bytes) with program 2 and 3 both utilizing the second core of the RP2040 in the blink process (program 3 hands off control in alternating pattern between the cores!). Additionally, the Makefile contains a recipe for debugging that allows the use of any CMSIS-DAP compliant debugger to debug all 3 programs, with special commands to reset the system in a manner that clears the inter-processor FIFOs and Spinlock (these are cleared on a cold-restart i.e. unplug and replug but not a debugger restart).

Ideally, this should allow for a very bare-bones exploration of programming and debugging the simplest possible programs both in a single and dual-thread program on the RP2040.

## Requirements
### Hardware
- Raspberry Pi Pico H (~[$5](https://www.adafruit.com/product/5525)) (to run the program)
- Raspberry Pi Debug Probe (~[$12](https://www.adafruit.com/product/5699)) or similar CMSIS-DAP compatible adapter (ST-Link would be another good choice for cheap if you're willing to purchase dubious clones of real hardware)
- Alternately: a second Pi Pico H(~[$5](https://www.adafruit.com/product/5525)) running [debugprobe](https://github.com/raspberrypi/debugprobe) and a jst adapter (~[$2](https://www.adafruit.com/product/5765))

- USB micro b cables (1 comes with debug probe)

### Software
- Gnu make 
- Gnu g++ 
- arm-none-eabi- gcc and Binutils (can download from [Arm](https://learn.arm.com/install-guides/gcc/arm-gnu/) or your package manager)
- Gnu gdb-multiarch (Note: On Fedora, where I tested this, gdb-multiarch and gdb are the ***SAME*** and on the system by default. You will need to replace gdb in the Makefile with your own command if it differs).
- python3
- openocd (only needed for debug)
- Gnu screen (only needed for debug)

## Setup
Clone this repository with submodules via 
`git clone --recurse-submodules`
followed by the url of this repo. Submodules are needed for the CRC (Cyclic Redundancy Check) at the end of the bootsector program as well as the UF2 creation.

For each example, running `make` in the folder should build a `.uf2` file in the directory that you can drag and drop onto the RP2040 to program without needing a debug adapter at all. Just hold the bootsel button on your board as you plug in the USB to your computer. The device should show up as a storage drive. Then drag and drop the `.uf2` into the folder. It should automatically unmount and your program will then be loaded!

Between all builds of your program, and in general if anything goes wrong, it is a good idea to run `make clean` to clean out the folder for the next build.

To debug, plug in the debug probe and desired board to program, and connect them via the 3-pin jst-sh adapter (one of [these](https://www.adafruit.com/product/6406), your probe should come with it). Make sure it goes into the header labeled D for debug and not the one labeled U for UART (this allows communication with the board). Then simply `make debug` to connect to your board over SWD, start an OpenOCD server, flash the chip, and open gdb on the target. To exit and kill the screen session type `ctrl-a + \`, that is to say, hold control then press a, let go, then press backslash. It may ask for a yes or no, type `y` then hit enter. Screen is a very powerful tool that lets you have multiple processes running in different windows at once. You can see the different windows and go between them easily with `ctrl-a + "`.

You can go between the 2 processor threads (needed to see everything in example 2 and 3) using `thread 1` and `thread 2`. To see where you are in source code, type `layout src`, and you can see where you are in assembly with `layout asm`. Swap focus between panes with `ctrl-x + o`. Close out of the opened asm/src panels with `tui disable` or `ctrl-x  a`.

The gdb initialization script provides an additional command for resetting the processors properly, `system_reset`. This command is needed because the SIO on the RP2040 does not clear when a hot reset (reset without cut power) occurs. For programs outside of the boot sector where code space is not at a premium, I would recommend clearing these registers during startup in code.

## Further Reading/Errata
RP2040 [datasheet](https://pip-assets.raspberrypi.com/categories/814-rp2040/documents/RP-008371-DS-2-rp2040-datasheet.pdf)

RP2040 [bootrom](https://github.com/raspberrypi/pico-bootrom-rp2040)

This repo is heavily based on the baremetal-rp2040 repo [here](https://github.com/vxj9800/bareMetalRP2040/tree/main). I recommend it tentatively as an introduction to RP2040 baremetal programming, but it does get some things very wrong that I must mention now.

1. Their CRC calculation is loaded into a C array source file, then passed back through GCC along with the ***ORIGINAL SOURCE FILES***. It is possible (but unlikely) that GCC will compile the original source differently now that a new input file is present (i.e. same level of optimization but a no-op used for alignment is changed). Any changes at a machine code level, even if identical for C behavior (or disassembly!) will result in the CRC no longer being valid. I fixed this issue by making CRC its own top-level linker section, loading it with zeroes as a dummy array, then replacing these with the real values in the executable, so we have no need to run the compiler again. This is not the only way, but a quick way.
2. Their flash initialization code is completely wrong in its understanding of TX_RX mode in the SSI peripheral. TX_RX mode works in such a way that every data frame you send through the tx buffer causes an equal and opposite data frame to be read ***at the same time***. As in, on the same clock cycle a bit of your tx goes out, a bit of rx is read in.  Therefore, to read the status registers, which requires an 8-bit transmission ***Followed*** by an 8-bit reception, you need to send 2 8-bit values into the tx fifo and receive 2: the second transmission is a dummy whose value does not matter, the first reception is a dummy whose value does not matter. This code snippet from [here](https://github.com/vxj9800/bareMetalRP2040/blob/main/02_xipAndFlash/boot2/bootStage2QuadIO.c) 
   ```     
       SSI_SSIENR = 1; // Enable SSI
       SSI_DR0 = 0x05; // Read Status Register 1
       SSI_DR0 = 0x35; // Read Status Register 2
       while ((~SSI_SR & (1 << 2)) || (SSI_SR & 1)); // Wait here while Transmit FIFO is not empty or SSI is busy
       uint8_t stReg1 = SSI_DR0; // Copy Status Register 1 value
       uint8_t stReg2 = SSI_DR0; // Copy Status Register 2 value 
   ```
   loads puts both commands into the transmit fifo (SSI_DR0 write) which means the first acts as command and the second as dummy. Then reads two values from the receive fifo as though both are the status register values, thereby putting a dummy into stReg1 and the real stReg1 into stReg2. The only reason this did not blow up the program is that status reg 1 and 2 both have something readable in the same bit location: RDY in stReg1 and QE in stReg2. As the flash will always be ready by the time the bootloader runs, the program erroneously assumes, always, that quad I/O is enabled. Thankfully for the program author, Quad I/O is always enabled for a Pi Pico, because the loaded and tested program from the factory (the factory blinky) sets it and it is nonvolatile and therefore remembers this forever. I have many more gripes, but the general gist is that you need to learn how to do the flash stuff from a different bootloader. Perhaps [here](https://github.com/rp-rs/rp2040-boot2/blob/main/src/boot2_w25q080.S) if you want to learn arm assembly while doing so.

For a discussion of the intended process of starting processor 1, look [here](https://pip-assets.raspberrypi.com/categories/814-rp2040/documents/RP-008371-DS-2-rp2040-datasheet.pdf#page=133), though I think the provided state machine is inelegant and inefficient and analyzing it to guarantee a better one (both in terms of startup clock cycles and symmetry/readability) is on the shortlist for future projects. You can see the processor 1 side of the state machine [here](https://github.com/raspberrypi/pico-bootrom-rp2040/blob/master/bootrom/bootrom_rt0.S) starting with `wait_for_vector`. It is a send-receive loop which logically should have a receive-send partner in core 0, however it cannot due to the possibility of the core 0's receive fifo being full when core 1 tries to send its first message. 
 
## Next Steps/Improvements
In the future, I would like to create a more complete stage 2 bootloader with some modular features such as

- Flash selection and configuration from a variety of options and speeds
- Clock tree initialization in as small of footprint as possible
- Processor 1 wakeup and routines
- UART/PIO configuration and communications

Though this will either be in assembly or make heavy use of `__asm__` inlines where necessary to achieve the smallest possible code size. The goal of such a bootloader would be the creation of minimal size programs and games over uart on the debugger.

It would also be fun to create a tiny library of utility functions for debugging as well as hooking into RTOS's. There is no cycle counter in the DWT unit on the RP2040, so Systick/PIOs may be necessary to create a debug cycle counter. 


