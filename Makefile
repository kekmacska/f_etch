# Compiler, Linker and Strip
CXX = clang++
LD = lld
STRIP = llvm-strip

# Output binary
TARGET = f_etch

# Source files
SRCS = fetch.cpp

# C flags
CFLAGS = -O3 -march=native -mtune=native \
         -falign-functions=32 -falign-loops=32 \
         -fno-math-errno -fno-trapping-math -ffast-math \
         -fno-semantic-interposition \
         -fomit-frame-pointer -fno-plt \
         -pipe -flto -Wall -Wno-unused \
         -fstrict-aliasing -fno-rtti -fno-exceptions \
         -fmerge-all-constants -ffunction-sections \
         -fdata-sections -fvisibility=hidden \
         -ftrivial-auto-var-init=zero \
         -fstack-protector-strong -fstack-clash-protection \
         -fcf-protection \
         -fstrict-flex-arrays=3 \
         -Wp,-D_FORTIFY_SOURCE=3 \
         -fstrict-vtable-pointers \
         -fno-asynchronous-unwind-tables

# C++ flags
CXXFLAGS = $(CFLAGS) \
           -std=c++23

# Linker flags
LDFLAGS = -fuse-ld=$(LD) \
          -Wl,--icf=safe \
          -Wl,--gc-sections \
          -Wl,-O3 \
          -Wl,-z,relro \
          -Wl,-z,now \
          -Wl,-z,noexecstack \
          -Wl,-z,separate-code \
          -flto -fno-plt

# Default target
all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@ $(LDFLAGS)
	$(STRIP) --strip-unneeded $@
	@printf "\nBuilt %s\n" "$@"

# Clean target
clean:
	rm -f $(TARGET)

.PHONY: all clean