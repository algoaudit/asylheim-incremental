# PS2 build of the RenderWare/librw test room.
# Toolchain: ps2dev v1.2.0 prebuilt tarball under ../ps2dev-v120 (see build.sh).
# librw's PS2 backend targets the old SCE SDK headers; compat/ bridges
# them to the open modern ps2sdk.
PS2DEV  ?= $(CURDIR)/../ps2dev-v120
PS2SDK  := $(PS2DEV)/ps2sdk
LIBRW   := ../librw

export PS2DEV PS2SDK
export PATH := $(PS2DEV)/ee/bin:$(PS2DEV)/dvp/bin:$(PS2DEV)/bin:$(PS2SDK)/bin:$(PATH)

CXX     := ee-g++
AR      := ee-ar
CPP     := cpp
DVPAS   := ee-dvp-as

CXXFLAGS := -O2 -DRW_PS2 -DLODEPNG_NO_COMPILE_CPP -DNDEBUG \
            -fno-exceptions -fno-common \
            -Icompat \
            -I$(LIBRW) -I$(LIBRW)/skeleton \
            -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include

OBJDIR  := build/obj
LIBOBJS := $(patsubst $(LIBRW)/%.cpp,$(OBJDIR)/%.o,$(wildcard $(LIBRW)/src/*.cpp)) \
           $(patsubst $(LIBRW)/%.cpp,$(OBJDIR)/%.o,$(wildcard $(LIBRW)/src/ps2/*.cpp)) \
           $(OBJDIR)/src/lodepng/lodepng.o
VUOBJS  := $(patsubst $(LIBRW)/src/ps2/vu1/%.dsm,$(OBJDIR)/vu1/%.o,$(wildcard $(LIBRW)/src/ps2/vu1/*.dsm))
APPOBJS := $(OBJDIR)/main_ps2.o $(OBJDIR)/skeleton.o $(OBJDIR)/camera.o $(OBJDIR)/ps2skel.o $(OBJDIR)/compat.o

LIBS := -L$(PS2SDK)/ee/lib -lkernel -lpad -ldma -lgraph -lcdvd -ldebug -lm

all: poc_ps2.elf

$(OBJDIR)/%.o: $(LIBRW)/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/vu1/%.o: $(LIBRW)/src/ps2/vu1/%.dsm
	mkdir -p $(dir $@)
	$(CPP) -x assembler-with-cpp "$<" | $(DVPAS) -I "$(dir $<)" -o "$@"

$(OBJDIR)/main_ps2.o: main_ps2.cpp
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/skeleton.o: $(LIBRW)/skeleton/skeleton.cpp
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/camera.o: $(LIBRW)/skeleton/camera.cpp
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/ps2skel.o: $(LIBRW)/skeleton/ps2.cpp
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/compat.o: compat.cpp
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

build/librw.a: $(LIBOBJS) $(VUOBJS)
	mkdir -p build
	$(AR) rcs $@ $(LIBOBJS) $(VUOBJS)

# Embedded IOP modules: makes poc_ps2.elf a single self-contained file.
EMBEDOBJS := $(OBJDIR)/embedded/sio2man_embed.o $(OBJDIR)/embedded/padman_embed.o

$(OBJDIR)/embedded/sio2man_embed.o: $(PS2SDK)/iop/irx/sio2man.irx
	mkdir -p $(OBJDIR)/embedded
	cd $(dir $<) && ee-objcopy -I binary -O elf32-littlemips sio2man.irx $(abspath $@)

$(OBJDIR)/embedded/padman_embed.o: $(PS2SDK)/iop/irx/padman.irx
	mkdir -p $(OBJDIR)/embedded
	cd $(dir $<) && ee-objcopy -I binary -O elf32-littlemips padman.irx $(abspath $@)

poc_ps2.elf: $(APPOBJS) $(EMBEDOBJS) build/librw.a
	$(CXX) -o $@ $(APPOBJS) $(EMBEDOBJS) build/librw.a $(LIBS)

clean:
	rm -rf build poc_ps2.elf

.PHONY: all clean
