obj-m += physmem_access.o

KDIR := /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

all:
	make -C $(KDIR) M=$(PWD) modules

clean:
	make -C $(KDIR) M=$(PWD) clean

install:
	sudo insmod physmem_access.ko
	sudo chmod 666 /dev/physmem

uninstall:
	sudo rmmod physmem_access
