CXX = clang++
CXXFLAGS = -target x86_64-unknown-windows -ffreestanding -fno-builtin -fshort-wchar -mno-red-zone -fno-exceptions -fno-rtti -Wall -Wextra -O2
LDFLAGS = -target x86_64-unknown-windows -nostdlib -Wl,-entry:efi_main -Wl,-subsystem:efi_application -fuse-ld=lld

all: BOOTX64.EFI

BOOTX64.EFI: bootloader.cpp
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ $<

clean:
	rm -f BOOTX64.EFI
