CXX = clang++
CXXFLAGS = -target x86_64-unknown-windows -ffreestanding -fno-builtin -fshort-wchar -mno-red-zone -Wall -Wextra -O3 -std=c++20
LDFLAGS = -target x86_64-unknown-windows -nostdlib -Wl,-entry:efi_main -Wl,-subsystem:efi_application -fuse-ld=lld

all: BOOTX64.EFI

BOOTX64.EFI: bootloader.o
	$(CXX) $(LDFLAGS) -o $@ $^

bootloader.o: bootloader.cpp ehw_core_matrix.hpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

clean:
	rm -f *.o BOOTX64.EFI
