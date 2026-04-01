NDLESS_SDK := $(HOME)/Ndless/ndless-sdk
GXX        := nspire-g++
LD         := nspire-ld
GENZEHN    := genzehn

GXXFLAGS := \
    -std=c++11 \
    -O2 \
    -marm \
    -fno-exceptions \
    -fno-rtti \
    -I$(NDLESS_SDK)/include

LDFLAGS := -Wl,--gc-sections

SRCS := \
    main.cpp \
    draw.cpp \
    world.cpp \
    textures.cpp \
    nspire_compat.cpp

HEADERS := \
    worldgen.h \
    world_io.h \
    player.h \
    block.h \
    world.h \
    textures.h \
    draw.h \
    ui.h \
    nspire_compat.h

OBJS   := $(patsubst %.cpp,%.o,$(SRCS))
TARGET := blocks

.PHONY: all clean

all: $(TARGET).tns

$(TARGET).elf: $(OBJS)
	$(LD) $^ -o $@ $(LDFLAGS)

$(TARGET).tns: $(TARGET).elf
	$(GENZEHN) --input $< --output $@ --name "Blocks"

%.o: %.cpp $(HEADERS)
	$(GXX) $(GXXFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).tns
