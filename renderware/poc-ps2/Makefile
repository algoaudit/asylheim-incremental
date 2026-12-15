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

CXXFLAGS := -O3 -fsingle-precision-constant -DRW_PS2 -DLODEPNG_NO_COMPILE_CPP -DNDEBUG -DLUA_USE_C89=1 \
            -Wall -Wno-unused-parameter \
            -fno-exceptions -fno-common \
            -Icompat -Ilualib/lua-5.4.7/src \
            -I$(LIBRW) -I$(LIBRW)/skeleton \
            -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include
CC       := ee-gcc
CFLAGS   := -O2 -DLUA_USE_C89=1 -DLUA_USE_APICHECK=0 -fno-common -Wall -Wno-unused-parameter \
            -Ilualib/lua-5.4.7/src \
            -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include

OBJDIR  := build/obj
LIBOBJS := $(patsubst $(LIBRW)/%.cpp,$(OBJDIR)/%.o,$(wildcard $(LIBRW)/src/*.cpp)) \
           $(patsubst $(LIBRW)/%.cpp,$(OBJDIR)/%.o,$(wildcard $(LIBRW)/src/ps2/*.cpp)) \
           $(OBJDIR)/src/lodepng/lodepng.o
VUOBJS  := $(patsubst $(LIBRW)/src/ps2/vu1/%.dsm,$(OBJDIR)/vu1/%.o,$(wildcard $(LIBRW)/src/ps2/vu1/*.dsm))
APPOBJS := $(OBJDIR)/main_ps2.o $(OBJDIR)/skeleton.o $(OBJDIR)/camera.o $(OBJDIR)/ps2skel.o $(OBJDIR)/compat.o

# Lua 5.4.7 (echte Quelle unter lualib/, MIT-Lizenz dort): nur Kern +
# Basis-/String-/Table-/Math-Bibliothek; kein IO/OS/Package (EE-Stand).
LUASRC  := lapi lauxlib lbaselib lcode lctype ldebug ldo ldump lfunc lgc llex \
           lmathlib lmem lobject lopcodes lparser lstate lstring lstrlib \
           ltable ltablib ltm lundump lvm lzio
LUAOBJS := $(patsubst %,$(OBJDIR)/lua/%.o,$(LUASRC))

LIBS := -L$(PS2SDK)/ee/lib -lkernel -lpad -ldma -lgraph -ldraw -lpacket -lcdvd -ldebug -laudsrv -lmc -lm

all: poc_ps2.elf

$(OBJDIR)/%.o: $(LIBRW)/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/vu1/%.o: $(LIBRW)/src/ps2/vu1/%.dsm
	mkdir -p $(dir $@)
	$(CPP) -x assembler-with-cpp "$<" | $(DVPAS) -I "$(dir $<)" -o "$@"

$(OBJDIR)/main_ps2.o: main_ps2.cpp scene_tweaks.h village_data.h textures_embedded_v2.h meshes_embedded.h audio_sfx_v2.h signs_embedded.h wandbild_embedded.h font_embedded.h gta_bed_arson.h gta_combat_expansion.h gta_gambling_den.h gta_mob_mentality.h gta_ps2_box_spatial_turbo.h gta_ps2_gfx_sportheim_tennis_p55.h gta_ps2_gfx_canal_boathouse_p56.h gta_ps2_gfx_cemetery_belfry_p57.h gta_ps2_gfx_fire_training_p58.h gta_ps2_gfx_dorfgasthof_hof_p59.h gta_ps2_gfx_milestone_p60.h gta_ps2_emitbox_fast.h gta_ps2_gfx_watermill_p61.h gta_ps2_gfx_farm_shop_p62.h gta_ps2_gfx_blacksmith_p63.h gta_ps2_gfx_stellwerk_p64.h gta_ps2_gfx_wasserturm_p65.h gta_ps2_gfx_bauhof_p66.h gta_ps2_gfx_windmuehle_p67.h gta_ps2_gfx_freibad_p68.h gta_ps2_gfx_ziegelei_p69.h gta_ps2_gfx_molkerei_p70.h gta_ps2_gfx_reitstall_p71.h gta_ps2_gfx_saegewerk_p72.h gta_ps2_gfx_gaertnerei_p73.h gta_ps2_gfx_imkerei_p74.h gta_ps2_gfx_mosterei_p75.h gta_ps2_gfx_toepferei_p76.h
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

$(OBJDIR)/lua/%.o: lualib/lua-5.4.7/src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/librw.a: $(LIBOBJS) $(VUOBJS)
	mkdir -p build
	$(AR) rcs $@ $(LIBOBJS) $(VUOBJS)

# Embedded IOP modules: makes poc_ps2.elf a single self-contained file.
EMBEDOBJS := $(OBJDIR)/embedded/sio2man_embed.o $(OBJDIR)/embedded/padman_embed.o \
             $(OBJDIR)/embedded/libsd_embed.o $(OBJDIR)/embedded/audsrv_embed.o \
             $(OBJDIR)/embedded/cdfs_embed.o

$(OBJDIR)/embedded/sio2man_embed.o: $(PS2SDK)/iop/irx/sio2man.irx
	mkdir -p $(OBJDIR)/embedded
	cd $(dir $<) && ee-objcopy -I binary -O elf32-littlemips sio2man.irx $(abspath $@)

$(OBJDIR)/embedded/padman_embed.o: $(PS2SDK)/iop/irx/padman.irx
	mkdir -p $(OBJDIR)/embedded
	cd $(dir $<) && ee-objcopy -I binary -O elf32-littlemips padman.irx $(abspath $@)

$(OBJDIR)/embedded/libsd_embed.o: $(PS2SDK)/iop/irx/libsd.irx
	mkdir -p $(OBJDIR)/embedded
	cd $(dir $<) && ee-objcopy -I binary -O elf32-littlemips libsd.irx $(abspath $@)

$(OBJDIR)/embedded/audsrv_embed.o: $(PS2SDK)/iop/irx/audsrv.irx
	mkdir -p $(OBJDIR)/embedded
	cd $(dir $<) && ee-objcopy -I binary -O elf32-littlemips audsrv.irx $(abspath $@)

$(OBJDIR)/embedded/cdfs_embed.o: $(PS2SDK)/iop/irx/cdfs.irx
	mkdir -p $(OBJDIR)/embedded
	cd $(dir $<) && ee-objcopy -I binary -O elf32-littlemips cdfs.irx $(abspath $@)

poc_ps2.elf: $(APPOBJS) $(EMBEDOBJS) $(LUAOBJS) build/librw.a
	$(CXX) -o $@ $(APPOBJS) $(EMBEDOBJS) $(LUAOBJS) build/librw.a $(LIBS)

clean:
	rm -rf build poc_ps2.elf

.PHONY: all clean
