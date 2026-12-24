# Compiler, Linker and Strip
CXX = clang++
LD = lld
STRIP = llvm-strip

TARGET = f_etch
SRCS = fetch.cpp

# Detect Android target
ANDROID := $(findstring android,$(shell $(CXX) -dumpmachine))

CXXFLAGS = -O3 -march=native -mtune=native \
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
           -fstrict-flex-arrays=3 \
           -Wp,-D_FORTIFY_SOURCE=3 \
           -fstrict-vtable-pointers \
           -fno-asynchronous-unwind-tables \
           -std=c++23

ifneq ($(ANDROID),)
    CXXFLAGS += -march=armv8-a
else
    CXXFLAGS += -march=native -mtune=native -fcf-protection
endif

LDFLAGS = -fuse-ld=$(LD) \
          -Wl,--icf=safe \
          -Wl,--gc-sections \
          -Wl,-O3 \
          -Wl,-z,relro \
          -Wl,-z,now \
          -Wl,-z,noexecstack \
          -Wl,-z,separate-code \
          -flto -fno-plt

all: $(TARGET)

$(TARGET): $(SRCS)
	$(CXX) $(CXXFLAGS) $(SRCS) -o $@ $(LDFLAGS)
	$(STRIP) --strip-unneeded $@
	@printf "\nBuilt %s\n" "$@"

clean:
	rm -f $(TARGET)

.PHONY: all clean