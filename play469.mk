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

CXXFLAGS := -O3 -fsingle-precision-constant -DRW_PS2 -DLODEPNG_NO_COMPILE_CPP -DNDEBUG -DASYLHEIM_504=1 -DLUA_USE_C89=1 \
            -Wall -Wno-unused-parameter \
            -fno-exceptions -fno-common \
            -Icompat -Ilualib/lua-5.4.7/src \
            -I$(LIBRW) -I$(LIBRW)/skeleton \
            -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include
# 366-FAHRT QA-ELF (nie Ship): ASYLHEIM_QA_HOFKAMERA=1 make all
# optional ASYLHEIM_QA_X/Y/YAW als Make-Variablen (Zahlen, s. play469_main.cpp).
ifdef ASYLHEIM_QA_HOFKAMERA
CXXFLAGS += -DASYLHEIM_QA_HOFKAMERA=1
endif
ifdef ASYLHEIM_QA_X
CXXFLAGS += -DASYLHEIM_QA_X=$(ASYLHEIM_QA_X)
endif
ifdef ASYLHEIM_QA_Y
CXXFLAGS += -DASYLHEIM_QA_Y=$(ASYLHEIM_QA_Y)
endif
ifdef ASYLHEIM_QA_YAW
CXXFLAGS += -DASYLHEIM_QA_YAW=$(ASYLHEIM_QA_YAW)
endif
# 546b QA-ELF (nie Ship): ASYLHEIM_QA546B=1 make -f play469.mk
ifdef ASYLHEIM_QA546B
CXXFLAGS += -DASYLHEIM_QA546B=1
endif
# 550 (V54): echte Spielerfigur als fester Stand (Default AN)
CXXFLAGS += -DASYLHEIM_FIG550=1
# 551e VU1-Renderpfad im Normal-Build AN (Autos+Welt ueber Display-Listen); ASYLHEIM_VU1_551= (leer) schaltet ab
ASYLHEIM_VU1_551 ?= 1
ifdef ASYLHEIM_VU1_551
CXXFLAGS += -DASYLHEIM_VU1_551=1
endif
ifdef ASYLHEIM_VU1_551_REPEAT
CXXFLAGS += -DASYLHEIM_VU1_551_REPEAT=$(ASYLHEIM_VU1_551_REPEAT)
endif
CC       := ee-gcc
CFLAGS   := -O2 -DLUA_USE_C89=1 -DLUA_USE_APICHECK=0 -fno-common -Wall -Wno-unused-parameter \
            -Ilualib/lua-5.4.7/src \
            -I$(PS2SDK)/ee/include -I$(PS2SDK)/common/include

OBJDIR  := build/obj
LIBOBJS := $(patsubst $(LIBRW)/%.cpp,$(OBJDIR)/%.o,$(wildcard $(LIBRW)/src/*.cpp)) \
           $(patsubst $(LIBRW)/%.cpp,$(OBJDIR)/%.o,$(wildcard $(LIBRW)/src/ps2/*.cpp)) \
           $(OBJDIR)/src/lodepng/lodepng.o
VUOBJS  := $(patsubst $(LIBRW)/src/ps2/vu1/%.dsm,$(OBJDIR)/vu1/%.o,$(wildcard $(LIBRW)/src/ps2/vu1/*.dsm))
APPOBJS := $(OBJDIR)/play469_main.o $(OBJDIR)/skeleton.o $(OBJDIR)/camera.o $(OBJDIR)/ps2skel.o $(OBJDIR)/play469_compat.o $(OBJDIR)/feat_565_lod0.o $(OBJDIR)/feat_574_lod0.o

# Lua 5.4.7 (echte Quelle unter lualib/, MIT-Lizenz dort): nur Kern +
# Basis-/String-/Table-/Math-Bibliothek; kein IO/OS/Package (EE-Stand).
LUASRC  := lapi lauxlib lbaselib lcode lctype ldebug ldo ldump lfunc lgc llex \
           lmathlib lmem lobject lopcodes lparser lstate lstring lstrlib \
           ltable ltablib ltm lundump lvm lzio
LUAOBJS := $(patsubst %,$(OBJDIR)/lua/%.o,$(LUASRC))

LIBS := -L$(PS2SDK)/ee/lib -lkernel -lpad -ldma -lgraph -ldraw -lpacket -lcdvd -ldebug -laudsrv -lps2snd -lmc -lm

all: play469.elf

$(OBJDIR)/%.o: $(LIBRW)/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/vu1/%.o: $(LIBRW)/src/ps2/vu1/%.dsm
	mkdir -p $(dir $@)
	$(CPP) -x assembler-with-cpp "$<" | $(DVPAS) -I "$(dir $<)" -o "$@"

# Lokale Header von play469_main.cpp: alle direkten #include "..." plus
# Lua-Kette (lua.h/lauxlib.h/lualib.h -> luaconf.h). Nur poc-ps2-eigene
# Dateien; SDK-Header (<...>) fehlen bewusst. P69-P76 stehen unten
# explizit (Pruefanker, kein Wildcard). Neuer Header: hier eintragen,
# _test/verify_ps2_make_deps_311.py prueft die Vollstaendigkeit.
MAINPS2_HDRS := gta_ps2_photo_polish.h scene_tweaks.h play469_village_data.h \
                play469_textures_embedded_v2.h play469_meshes_embedded.h audio_sfx_v2.h \
                play469_signs_embedded.h wandbild_pal8_embedded.h figur_atlas548_embedded.h feat_557f.h feat_565.h feat_565_lod0_data.h feat_574.h feat_574_lod0_data.h feat_560.h play469_stempel.h play469_stempel_data.h font_embedded.h \
                telefon_pcm.h voice_pcm.h \
                gta_bed_arson.h gta_combat_expansion.h gta_tennis_ball.h gta_gambling_den.h \
                gta_mob_mentality.h gta_hesepe_discovery.h \
                gta_radio_eq_banner.h gta_trophies_toast.h gta_weapons_vfx.h \
                gta_substance.h gta_razor.h gta_shaman_ghost.h \
                gta_ps2_box_spatial_turbo.h gta_ps2_emitbox_fast.h \
                gta_ps2_gfx_guardrails_posts.h gta_ps2_gfx_bus_shelters.h \
                gta_ps2_gfx_heim_expansions_3d.h gta_ps2_gfx_bulli_upgrades.h \
                gta_ps2_gfx_hero_polish.h gta_ps2_gfx_crossing_clock.h \
                gta_ps2_gfx_hall_interior.h gta_ps2_gfx_village_charm.h \
                gta_ps2_gfx_particles.h gta_ps2_gfx_rain_puddles.h \
                gta_ps2_gfx_water_flags.h gta_ps2_gfx_sky_celestials.h \
                gta_ps2_gfx_traffic_lights.h \
                gta_ps2_gfx_streetlife_p19.h gta_ps2_gfx_campus_gate_p29.h \
                gta_ps2_gfx_canal_lock_p30.h gta_ps2_gfx_upper_facades_p31.h \
                gta_ps2_gfx_hall_arch_p32.h gta_ps2_gfx_village_crafts_p33.h \
                gta_ps2_gfx_bahnhof_p34.h gta_ps2_gfx_gantry_pond_p35.h \
                gta_ps2_gfx_village_core_p36.h gta_ps2_gfx_landmarks_p37.h \
                gta_ps2_gfx_schoolyard_p38.h gta_ps2_gfx_rural_farm_p39.h \
                gta_ps2_gfx_biergarten_park_p40.h gta_ps2_gfx_kleingaerten_p41.h \
                gta_ps2_gfx_postfx_p42.h gta_ps2_gfx_maibaum_p43.h \
                gta_ps2_gfx_trafoturm_p44.h gta_ps2_gfx_radio_mast_p45.h \
                gta_ps2_gfx_buecherzelle_p46.h gta_ps2_gfx_trade_totems_p47.h \
                gta_ps2_gfx_wellhouse_p49.h gta_ps2_gfx_milestone_p50.h \
                gta_ps2_gfx_church_arch_p51.h gta_ps2_gfx_watchtower_p52.h \
                gta_ps2_gfx_wochenmarkt_p53.h gta_ps2_gfx_bahnhof_platform_p54.h \
                gta_ps2_gfx_sportheim_tennis_p55.h gta_ps2_gfx_canal_boathouse_p56.h \
                gta_ps2_gfx_cemetery_belfry_p57.h gta_ps2_gfx_fire_training_p58.h \
                gta_ps2_gfx_dorfgasthof_hof_p59.h gta_ps2_gfx_milestone_p60.h \
                gta_ps2_gfx_watermill_p61.h gta_ps2_gfx_farm_shop_p62.h \
                gta_ps2_gfx_blacksmith_p63.h gta_ps2_gfx_stellwerk_p64.h \
                gta_ps2_gfx_wasserturm_p65.h gta_ps2_gfx_bauhof_p66.h \
                gta_ps2_gfx_windmuehle_p67.h gta_ps2_gfx_freibad_p68.h \
                gta_ps2_gfx_ziegelei_p69.h gta_ps2_gfx_molkerei_p70.h \
                gta_ps2_gfx_reitstall_p71.h gta_ps2_gfx_saegewerk_p72.h \
                gta_ps2_gfx_gaertnerei_p73.h gta_ps2_gfx_imkerei_p74.h \
                gta_ps2_gfx_mosterei_p75.h gta_ps2_gfx_toepferei_p76.h gta_ps2_gfx_fahrradwerkstatt_p77.h gta_ps2_gfx_dorfbackhaus_p78.h gta_ps2_gfx_wetterstation_p79.h gta_ps2_gfx_freilichtbuehne_p80.h \
                lualib/lua-5.4.7/src/lua.h lualib/lua-5.4.7/src/lauxlib.h \
                lualib/lua-5.4.7/src/lualib.h lualib/lua-5.4.7/src/luaconf.h \
                $(LIBRW)/skeleton/skeleton.h

$(OBJDIR)/play469_main.o: play469_main.cpp $(MAINPS2_HDRS) p477_map.h p485_bank.h p485_mixer.h p495_spu2.h p495_stream.h p495_eemix.h p486_font.h p486_signs.h p549_signs.h play469_gta_dorf_alltag.h play469_gta_dorf_mission394.h play469_logos_embedded.h play469_meshes_embedded.h play469_signs_embedded.h play469_textures_embedded_v2.h play469_village_data.h routeleben465.h feat_518.h feat_518bc.h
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

$(OBJDIR)/feat_565_lod0.o: feat_565_lod0.cpp feat_565_lod0_data.h
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/feat_574_lod0.o: feat_574_lod0.cpp feat_574_lod0_data.h
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/play469_compat.o: play469_compat.cpp compat/libdma.h compat/libgraph.h compat/libpc.h
	mkdir -p $(OBJDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJDIR)/lua/%.o: lualib/lua-5.4.7/src/%.c
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

build/librw.a: $(LIBOBJS) $(VUOBJS)
	mkdir -p build
	$(AR) rcs $@ $(LIBOBJS) $(VUOBJS)

# Embedded IOP modules: makes play469.elf a single self-contained file.
EMBEDOBJS := $(OBJDIR)/embedded/sio2man_embed.o $(OBJDIR)/embedded/padman_embed.o \
             $(OBJDIR)/embedded/libsd_embed.o $(OBJDIR)/embedded/audsrv_embed.o \
             $(OBJDIR)/embedded/cdfs_embed.o $(OBJDIR)/embedded/ps2snd_embed.o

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

$(OBJDIR)/embedded/ps2snd_embed.o: $(PS2SDK)/iop/irx/ps2snd.irx
	mkdir -p $(OBJDIR)/embedded
	cd $(dir $<) && ee-objcopy -I binary -O elf32-littlemips ps2snd.irx $(abspath $@)

play469.elf: $(APPOBJS) $(EMBEDOBJS) $(LUAOBJS) build/librw.a
	$(CXX) -o $@ $(APPOBJS) $(EMBEDOBJS) $(LUAOBJS) build/librw.a $(LIBS)

clean:
	rm -rf build play469.elf

.PHONY: all clean
