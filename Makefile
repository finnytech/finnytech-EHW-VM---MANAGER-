CXX ?= clang++
CXXFLAGS ?= -target x86_64-unknown-windows -ffreestanding -fno-builtin -fshort-wchar -mno-red-zone -Wall -Wextra -O3 -I/usr/lib/llvm-18/include/c++/v1 -std=c++20
LDFLAGS ?= -target x86_64-unknown-windows -nostdlib -Wl,-entry:efi_main -Wl,-subsystem:efi_application -Wl,-nodefaultlib -fuse-ld=lld

all: BOOTX64.EFI

BOOTX64.EFI: bootloader.cpp ehw_core_matrix.hpp
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o $@ bootloader.cpp

clean:
	rm -f BOOTX64.EFI
