CC = gcc
CFLAGS = -Wall -Wextra -O2 -std=c11
LDFLAGS =

TARGETS = flash_spi fit_patcher

all: $(TARGETS)

flash_spi: flash_spi.c spi_controller.c spi_controller.h
	$(CC) $(CFLAGS) -o flash_spi flash_spi.c spi_controller.c $(LDFLAGS)

fit_patcher: fit_patcher.c
	$(CC) $(CFLAGS) -o fit_patcher fit_patcher.c $(LDFLAGS)

clean:
	rm -f $(TARGETS) *.o

.PHONY: all clean
