# Source code files
BOOT2 = boot2Blinky
COMPCRC = compCrc32
CRCVALUE = crc
LNKSCRIPT = link.ld

# Directory to create temporary build files in
BUILDDIR = build

# Compilation related variables
TOOLCHAIN = arm-none-eabi-
CFLAGS ?= -mcpu=cortex-m0plus -Og -g
LDFLAGS ?= -T link.ld -nostdlib

# Utilities path
UTILS = ../utils

build: makeDir $(BUILDDIR)/$(BOOT2).bin $(BUILDDIR)/$(BOOT2).uf2 copyUF2

makeDir:
	mkdir -p $(BUILDDIR)

$(BUILDDIR)/$(COMPCRC).out : $(COMPCRC).cpp
	g++ -I $(UTILS) $(COMPCRC).cpp -o $(BUILDDIR)/$(COMPCRC).out

$(BUILDDIR)/$(BOOT2).bin: $(BOOT2).c $(BUILDDIR)/$(COMPCRC).out 
	$(TOOLCHAIN)gcc $(CFLAGS) $(LDFLAGS) $(BOOT2).c -o $(BUILDDIR)/$(BOOT2)_temp.elf
	$(TOOLCHAIN)objcopy -j .boot2 -O binary $(BUILDDIR)/$(BOOT2)_temp.elf $(BUILDDIR)/$(BOOT2)_temp.bin
	./$(BUILDDIR)/$(COMPCRC).out $(BUILDDIR)/$(BOOT2)_temp.bin 
	$(TOOLCHAIN)objcopy --update-section .crc=$(BUILDDIR)/crc.bin $(BUILDDIR)/$(BOOT2)_temp.elf $(BUILDDIR)/$(BOOT2).elf
	$(TOOLCHAIN)objcopy -O binary $(BUILDDIR)/$(BOOT2).elf $@

$(BUILDDIR)/$(BOOT2).uf2: $(BUILDDIR)/$(BOOT2).bin
	python3 $(UTILS)/uf2/utils/uf2conv.py -b 0x10000000 -f 0xe48bff56 -c $(BUILDDIR)/$(BOOT2).bin -o $@

copyUF2: $(BUILDDIR)/$(BOOT2).uf2
	cp $(BUILDDIR)/$(BOOT2).uf2 ./$(BOOT2).uf2

clean:
	rm -rf $(BUILDDIR) $(BOOT2).uf2


debug: makeDir $(BUILDDIR)/$(BOOT2).uf2
	screen -dmS blinky
	screen -X -S blinky screen openocd -f openocd.cfg -c "program $(BUILDDIR)/$(BOOT2).elf verify"
	screen -X -S blinky -p 0 screen gdb -x debug.gdb $(BUILDDIR)/$(BOOT2).elf
	screen -r -S blinky
