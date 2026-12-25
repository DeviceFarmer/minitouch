APP_ABI := all

# Disable PIE for SDK <16 support. Enable manually for >=5.0
# where necessary.
APP_PIE := false

# Align LOAD segments to 16 KB so that the binaries also load on Android
# 15+ devices with 16 KB page sizes. Those do not run 32-bit code, and with
# NDK 23 the alignment would make RELRO overrun its segment on x86.
ifneq ($(filter arm64-v8a x86_64,$(TARGET_ARCH_ABI)),)
APP_LDFLAGS += -Wl,-z,max-page-size=16384 -Wl,-z,common-page-size=16384
endif
