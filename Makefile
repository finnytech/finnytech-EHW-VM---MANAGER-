CXX = clang++
CXXFLAGS = -target x86_64-unknown-windows -ffreestanding -fno-builtin -fshort-wchar -mno-red-zone -Wall -Wextra -O3 -I/usr/lib/llvm-18/include/c++/v1
LDFLAGS = -target x86_64-unknown-windows -nostdlib -Wl,-entry:efi_main -Wl,-subsystem:efi_application -fuse-ld=lld -Wl,-nodefaultlib

BOOTX64.EFI: bootloader.cpp ehw_core_matrix.hpp
	$(CXX) $(CXXFLAGS) $(LDFLAGS) -o BOOTX64.EFI bootloader.cpp
