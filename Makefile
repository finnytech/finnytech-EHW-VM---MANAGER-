CXX = clang++
CXXFLAGS = -target x86_64-unknown-windows -ffreestanding -fno-builtin -fshort-wchar -mno-red-zone -Wall -Wextra -O3 -I. -std=c++20
LDFLAGS = -target x86_64-unknown-windows -nostdlib -Wl,-entry:efi_main -Wl,-subsystem:efi_application -fuse-ld=lld -Wl,-nodefaultlib

all: BOOTX64.EFI

BOOTX64.EFI: bootloader.cpp ehw_core_matrix.hpp cstdint
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ bootloader.cpp

clean:
	rm -f BOOTX64.EFI
