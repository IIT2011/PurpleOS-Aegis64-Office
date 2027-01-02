PURPLEOS_SYSROOT ?= /home/saptanshu-ganguly/x86_64-purpleos-sysroot
gb_CPUDEFS := -DX86_64 -DPURPLEOS

include $(GBUILDDIR)/platform/unxgcc.mk

gb_OSDEFS := \
	-DUNIX -DUNX \
	-D_REENTRANT \
	-DPURPLEOS \
	-DDISABLE_DYNLOADING \
	-DHAVE_UNIX_DLAPI=0 \
	-D_LARGEFILE64_SOURCE \
	-D_LARGEFILE_SOURCE \

gb_LinkTarget_CFLAGS += -DUNX -DPURPLEOS -DDISABLE_DYNLOADING -DHAVE_UNIX_DLAPI=0
gb_LinkTarget_CXXFLAGS += -DUNX -DPURPLEOS -DDISABLE_DYNLOADING -DHAVE_UNIX_DLAPI=0
gb_LinkTarget_LDFLAGS += -static -no-pie -fuse-ld=lld -Wl,--image-base=0x20000000 -Wl,-z,separate-loadable-segments -Wl,--allow-multiple-definition -Wl,--undefined-version -z max-page-size=4096 --sysroot=$(PURPLEOS_SYSROOT) -L$(PURPLEOS_SYSROOT)/lib $(wildcard $(WORKDIR)/UnpackedTarball/openssl/libcrypto.a)

gb_Executable_EXT := .bin
gb_Library_DLLEXT := .a
gb_LinkTarget_NO_UNDEFINED :=
