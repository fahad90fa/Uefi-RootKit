CC = gcc
CFLAGS = -Wall -Wextra -O2 -D_GNU_SOURCE
LDFLAGS = -lcurl -lssl -lcrypto

TARGET = uefi_beacond
SRCS = uefi_beacond.c
OBJS = $(SRCS:.c=.o)

INSTALL_DIR = /usr/local/bin
SERVICE_DIR = /etc/systemd/system

.PHONY: all clean install uninstall

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)
	@echo "[+] Built $(TARGET)"

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(TARGET) $(OBJS)
	@echo "[+] Cleaned build artifacts"

install: $(TARGET)
	@echo "[*] Installing $(TARGET) to $(INSTALL_DIR)..."
	install -m 755 $(TARGET) $(INSTALL_DIR)/$(TARGET)
	@echo "[*] Installing systemd service..."
	install -m 644 uefi_beacond.service $(SERVICE_DIR)/uefi_beacond.service
	systemctl daemon-reload
	@echo "[+] Installation complete"
	@echo ""
	@echo "Next steps:"
	@echo "  1. Edit /etc/uefi_beacond.conf with C2 server URL and shared key"
	@echo "  2. systemctl enable uefi_beacond"
	@echo "  3. systemctl start uefi_beacond"
	@echo "  4. systemctl status uefi_beacond"

uninstall:
	@echo "[*] Stopping and disabling service..."
	-systemctl stop uefi_beacond
	-systemctl disable uefi_beacond
	@echo "[*] Removing files..."
	rm -f $(INSTALL_DIR)/$(TARGET)
	rm -f $(SERVICE_DIR)/uefi_beacond.service
	systemctl daemon-reload
	@echo "[+] Uninstallation complete"
