CC      = arm-none-eabi-gcc
OBJCOPY = arm-none-eabi-objcopy
QEMU    = qemu-system-arm

CFLAGS  = -mcpu=cortex-m3 -mthumb -O2 -g -Wall -Wextra -ffreestanding -nostdlib
LDFLAGS = -T linker.ld -nostdlib -Wl,--gc-sections

SRC = startup.c main.c
OBJ = $(SRC:.c=.o)

all: fw.elf

fw.elf: $(OBJ) linker.ld
	$(CC) $(CFLAGS) $(OBJ) $(LDFLAGS) -o $@
	$(OBJCOPY) -O binary fw.elf fw.bin

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

run: fw.elf
	$(QEMU) -M mps2-an385 -cpu cortex-m3 -nographic -kernel fw.elf

clean:
	-@if exist *.o del /Q *.o
	-@if exist fw.elf del /Q fw.elf
	-@if exist fw.bin del /Q fw.bin

.PHONY: all run clean
