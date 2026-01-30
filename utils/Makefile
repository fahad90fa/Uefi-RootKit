CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
LDFLAGS =

TARGETS = fw_injector

all: $(TARGETS)

fw_injector: ../stage3_firmware_injection/fw_injector.c uefi_fv_parser.c uefi_fv_parser.h
	$(CC) $(CFLAGS) -o ../stage3_firmware_injection/fw_injector \
		../stage3_firmware_injection/fw_injector.c uefi_fv_parser.c $(LDFLAGS)

clean:
	rm -f ../stage3_firmware_injection/fw_injector *.o

.PHONY: all clean
