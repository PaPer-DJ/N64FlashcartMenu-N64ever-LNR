PROJECT_NAME = N64FlashcartMenu

.DEFAULT_GOAL := all

SOURCE_DIR = src
ASSETS_DIR = assets
FILESYSTEM_DIR = filesystem
BUILD_DIR = build
OUTPUT_DIR = output

MENU_VERSION ?= "300"
MENU_BASE_VERSION ?= "V0.3.2"
BUILD_TIMESTAMP = "$(shell TZ='UTC' date "+%Y-%m-%d %H:%M:%S %:z")"

include $(N64_INST)/include/n64.mk

N64_ROM_SAVETYPE = none
N64_ROM_RTC = 1
N64_ROM_REGIONFREE = 1
N64_ROM_REGION = E

N64_CFLAGS += -iquote $(SOURCE_DIR) -iquote $(ASSETS_DIR) -I $(SOURCE_DIR)/libs -isystem $(SOURCE_DIR)/libs/miniz -flto=auto $(FLAGS)

SRCS = \
	main.c \
	boot/boot.c \
	boot/cheats.c \
	boot/lnr_lowpages.c \
	boot/cic.c \
	boot/reboot.S \
	flashcart/64drive/64drive_ll.c \
	flashcart/64drive/64drive.c \
	flashcart/flashcart_utils.c \
	flashcart/ed64/ed64_vseries.c \
	flashcart/ed64/ed64_xseries.c \
	flashcart/ed64/ed64_xseries_ll.c \
	flashcart/flashcart.c \
	flashcart/sc64/sc64_ll.c \
	flashcart/sc64/sc64.c \
	libs/libspng/spng/spng.c \
	libs/miniz/miniz_tdef.c \
	libs/miniz/miniz_tinfl.c \
	libs/miniz/miniz_zip.c \
	libs/miniz/miniz.c \
	menu/ini_parser.c \
	menu/actions.c \
	menu/rumble.c \
	menu/game_metadata.c \
	menu/game_special.c \
	menu/bookkeeping.c \
	menu/cart_load.c \
	menu/datel_codes.c \
	menu/disclink.c \
	menu/disk_info.c \
	menu/fonts.c \
	menu/hdmi.c \
	menu/library.c \
	menu/menu.c \
	menu/bgm.c \
	menu/music_stream.c \
	utils/utf_converter.c \
	menu/flac_stream.c \
	menu/mp3_player.c \
	menu/path.c \
	menu/png_decoder.c \
	menu/es_media.c \
	menu/snapshots.c \
	menu/rom_custom.c \
	menu/sharpness.c \
	menu/rom_info.c \
	menu/settings.c \
	menu/sound.c \
	menu/ui_components/background.c \
	menu/ui_components/boxart.c \
	menu/ui_components/shelf.c \
	menu/ui_components/common.c \
	menu/ui_components/context_menu.c \
	menu/ui_components/file_info.c \
	menu/ui_components/file_list.c \
	menu/ui_components/tabs.c \
	menu/usb_comm.c \
	menu/views/browser.c \
	menu/views/games_grid.c \
	menu/views/credits.c \
	menu/views/datel_code_editor.c \
	menu/views/error.c \
	menu/views/extract_file.c \
	menu/views/fault.c \
	menu/views/file_info.c \
	menu/views/history_favorites.c \
	menu/views/image_viewer.c \
	menu/views/text_viewer.c \
	menu/views/link_disc.c \
	menu/views/load_disk.c \
	menu/views/load_emulator.c \
	menu/views/load_rom.c \
	menu/views/music_player.c \
	menu/views/rom_boot.c \
	menu/views/startup.c \
	menu/views/system_info.c \
	menu/views/settings_editor.c \
	menu/views/rtc.c \
	menu/views/flashcart_info.c \
	menu/views/cpakfs_manager.c \
	menu/views/cpak_dump_info.c \
	menu/views/cpak_note_dump_info.c \
	utils/cpakfs_utils.c \
	utils/fs.c

FONTS = \
	Firple-Bold.ttf \
	LNRAccess-Bold.ttf

IMAGES = \
	splash.png \
	placeholder-cart.png \
	placeholder-disc.png \
	credits_logo.png

SOUNDS = \
	cursorsound.wav \
	back.wav \
	bgm.wav \
	enter.wav \
	error.wav \
	settings.wav \
	grid_move.wav \
	grid_enter.wav \
	grid_back.wav \
	launch.wav

# Also build grid SFX to output/menu/sounds/ so users can place their own to override
GRID_SFX_DIR   = $(OUTPUT_DIR)/menu/sounds
GRID_SFX_NAMES = grid_move grid_enter grid_back launch
GRID_SFX_FILES = $(addsuffix .wav64,$(addprefix $(GRID_SFX_DIR)/,$(GRID_SFX_NAMES)))

$(GRID_SFX_DIR)/%.wav64: $(ASSETS_DIR)/sounds/%.wav
	@mkdir -p $(GRID_SFX_DIR)
	@echo "    [AUDIO] $@"
	@$(N64_AUDIOCONV) --wav-compress 1 -o $(GRID_SFX_DIR) "$<"

OBJS = $(addprefix $(BUILD_DIR)/, $(addsuffix .o,$(basename $(SRCS))))
MINIZ_OBJS = $(filter $(BUILD_DIR)/libs/miniz/%.o,$(OBJS))
SPNG_OBJS = $(filter $(BUILD_DIR)/libs/libspng/%.o,$(OBJS))
DEPS = $(OBJS:.o=.d)

# --- Cover art delivery ------------------------------------------------------------------
# BAKE_BOXART=0 (DEFAULT)  covers load from the SD card at menu/metadata/<C>/<O>/<D>/...
#                          ROM stays ~1.9 MB. REQUIRED for EverDrive-64 X-series: the krikzz
#                          bootloader cannot load a 48 MB OS64.v64 at all (verified -- the
#                          official 48 MB release binary fails identically, so it is a
#                          boot-time ROM-size limit, not a runtime RAM limit and not our fix).
#                          Build the SD payload with tools/make_sdcard_boxart.sh.
# BAKE_BOXART=1            FULL: bake the artwork into DFS (~42 MiB). Will NOT boot on
#                          ED64 X-series. Kept only for SC64/64drive experiments.
#
# Baked path, when enabled: assets/images/boxart/<CODE>/<type>.png
# -> filesystem/boxart/<CODE>/<type>.sprite, loaded at runtime as rom:/boxart/<CODE>/<type>.sprite.
# Subdirectory structure is preserved (unlike the flat $(notdir ...) image rule), so codes
# don't collide.
BAKE_BOXART ?= 0

# Only the explicit FULL sc64 build can reclaim the unused ED64 X-Series
# staging space. Rebuild this object when switching targets in the same tree.
$(BUILD_DIR)/flashcart/ed64/ed64_xseries.o: .FORCE
$(BUILD_DIR)/menu/game_metadata.o: .FORCE
HOSTCC ?= cc
ifeq ($(BAKE_BOXART),1)
ifeq ($(MAKECMDGOALS),sc64)
# SummerCart64 uses SD. The optional target avoids linking the two 16 KiB
# NAND buffers used only by iQue Player. Other builds keep the SDK default.
ifeq ($(SC64_SD_ONLY),1)
$(BUILD_DIR)/flashcart/flashcart.o: FLAGS+=-DLNR_SC64_SD_ONLY
endif
$(BUILD_DIR)/flashcart/ed64/ed64_xseries.o: FLAGS+=-DLNR_SC64_FULL
# Prefer compact code for secondary views, archive and PNG support.
# Keep the renderer, loader, navigation, audio and hardware drivers at -O2.
SMALL_OBJS := $(filter-out $(BUILD_DIR)/menu/views/games_grid.o,$(filter $(BUILD_DIR)/menu/views/%.o,$(OBJS))) $(MINIZ_OBJS) $(SPNG_OBJS)
SMALL_OBJS += $(BUILD_DIR)/menu/rumble.o $(BUILD_DIR)/menu/settings.o $(BUILD_DIR)/menu/fonts.o
# Cold paths. Keep hardware I/O loops, audio, gallery and thumbnail code at -O2.
SMALL_OBJS += $(addprefix $(BUILD_DIR)/menu/,flac_stream.o ini_parser.o datel_codes.o disclink.o disk_info.o snapshots.o rom_custom.o sharpness.o rom_info.o cart_load.o bookkeeping.o)
SMALL_OBJS += $(filter $(BUILD_DIR)/utils/%.o $(BUILD_DIR)/boot/%.o,$(OBJS))
SMALL_OBJS += $(addprefix $(BUILD_DIR)/menu/,library.o usb_comm.o game_special.o game_metadata.o hdmi.o path.o png_decoder.o ui_components/file_list.o ui_components/file_info.o ui_components/context_menu.o ui_components/tabs.o)
SMALL_OBJS += $(BUILD_DIR)/flashcart/flashcart.o $(BUILD_DIR)/flashcart/flashcart_utils.o
# Compact the one-time setup as well. Audio, decoders and gallery keep their flags.
SMALL_OBJS += $(BUILD_DIR)/menu/menu.o
$(SMALL_OBJS): N64_CFLAGS+=-Os
# Store the long descriptions in DragonFS. Only the index belongs in RAM.
ROM_DESCRIPTIONS := $(FILESYSTEM_DIR)/descriptions.bin
$(BUILD_DIR)/menu/game_metadata.o: FLAGS+=-DLNR_SC64_FULL -iquote $(BUILD_DIR)/menu
$(BUILD_DIR)/menu/game_metadata.o: $(BUILD_DIR)/menu/game_metadata_rom.h
$(BUILD_DIR)/menu/game_metadata_rom.h $(ROM_DESCRIPTIONS) &: tools/pack_descriptions.c tools/player_limits.inc src/menu/game_metadata_db.h src/menu/game_catalog_es.h
	@mkdir -p $(BUILD_DIR)/menu $(FILESYSTEM_DIR)
	@$(HOSTCC) -std=c11 -O2 tools/pack_descriptions.c -o $(BUILD_DIR)/pack_descriptions
	@$(BUILD_DIR)/pack_descriptions $(BUILD_DIR)/menu/game_metadata_rom.h.tmp $(ROM_DESCRIPTIONS).tmp
	@mv $(ROM_DESCRIPTIONS).tmp $(ROM_DESCRIPTIONS)
	@mv $(BUILD_DIR)/menu/game_metadata_rom.h.tmp $(BUILD_DIR)/menu/game_metadata_rom.h
endif
endif

BOXART_PNGS    = $(shell find $(ASSETS_DIR)/images/boxart -name '*.png' ! -name 'back.png' 2>/dev/null)
ifeq ($(BAKE_BOXART),1)
BOXART_SPRITES = $(patsubst $(ASSETS_DIR)/images/%.png,$(FILESYSTEM_DIR)/%.sprite,$(BOXART_PNGS))
else
BOXART_SPRITES =
endif

FILESYSTEM = \
	$(addprefix $(FILESYSTEM_DIR)/, $(notdir $(FONTS:%.ttf=%.font64))) \
	$(addprefix $(FILESYSTEM_DIR)/, $(notdir $(SOUNDS:%.wav=%.wav64))) \
	$(addprefix $(FILESYSTEM_DIR)/, $(notdir $(IMAGES:%.png=%.sprite))) \
	$(BOXART_SPRITES) \
	$(FILESYSTEM_DIR)/screensaver.idx $(FILESYSTEM_DIR)/01-Anden-de-neon.wav64

$(FILESYSTEM_DIR)/01-Anden-de-neon.wav64: tools/lnr-music/demo/01-Anden-de-neon.wav
	@mkdir -p $(FILESYSTEM_DIR)
	@$(N64_AUDIOCONV) --wav-compress 1 --wav-loop true -o $(FILESYSTEM_DIR) "$<"

$(MINIZ_OBJS): N64_CFLAGS+=-Wno-unused-function -fcompare-debug-second
$(SPNG_OBJS): N64_CFLAGS+=-DSPNG_USE_MINIZ -fcompare-debug-second
# Both faces stay resident. The charset keeps the same UI symbols in both.
MENU_CHARSET = $(ASSETS_DIR)/fonts/menu-latin.txt
$(FILESYSTEM_DIR)/Firple-Bold.font64 $(FILESYSTEM_DIR)/LNRAccess-Bold.font64: Makefile $(MENU_CHARSET)
$(FILESYSTEM_DIR)/Firple-Bold.font64: MKFONT_FLAGS+=--compress 1 --outline 1 --size 15 --charset $(MENU_CHARSET) --ellipsis 2026,1
$(FILESYSTEM_DIR)/LNRAccess-Bold.font64: MKFONT_FLAGS+=--compress 1 --outline 1 --size 17 --no-kerning --charset $(MENU_CHARSET) --ellipsis 2026,1

$(FILESYSTEM_DIR)/placeholder-cart.sprite: MKSPRITE_FLAGS+=--format RGBA32
$(FILESYSTEM_DIR)/placeholder-disc.sprite: MKSPRITE_FLAGS+=--format RGBA32
$(FILESYSTEM_DIR)/credits_logo.sprite: MKSPRITE_FLAGS+=--format RGBA32
$(FILESYSTEM_DIR)/%.wav64: AUDIOCONV_FLAGS=--wav-compress 1

$(@info $(shell mkdir -p ./$(FILESYSTEM_DIR) &> /dev/null))

$(FILESYSTEM_DIR)/%.font64: $(ASSETS_DIR)/fonts/%.ttf
	@echo "    [FONT] $@"
	@$(N64_MKFONT) $(MKFONT_FLAGS) -o $(FILESYSTEM_DIR) "$<"

$(FILESYSTEM_DIR)/%.wav64: $(ASSETS_DIR)/sounds/%.wav
	@echo "    [AUDIO] $@"
	@$(N64_AUDIOCONV) $(AUDIOCONV_FLAGS) -o $(FILESYSTEM_DIR) "$<"

$(FILESYSTEM_DIR)/%.sprite: $(ASSETS_DIR)/images/%.png
	@echo "    [SPRITE] $@"
	@$(N64_MKSPRITE) $(MKSPRITE_FLAGS) -o $(dir $@) "$<"

# Boxart sprites: RGBA16 keeps photo-like art small. cart3d (grey 3D cartridge renders) used
# to bake RGBA32 to avoid 5-bit grey-plastic banding -- but ORDERED dithering removes that
# banding at half the bytes, so cart3d is now RGBA16 + dither (the big size win for the full
# LaunchBox re-source). Other types: plain RGBA16 (printed art doesn't band).
MKBOXART_FMT = RGBA16
MKBOXART_DITHER =
# Guarded: with BAKE_BOXART=0 the filter yields nothing, and a rule with an empty target list is
# a make syntax error ("*** No targets").
ifeq ($(BAKE_BOXART),1)
$(filter %/cart3d.sprite,$(BOXART_SPRITES)): MKBOXART_DITHER := --dither ORDERED
endif
$(FILESYSTEM_DIR)/boxart/%.sprite: $(ASSETS_DIR)/images/boxart/%.png
	@mkdir -p $(dir $@)
	@$(N64_MKSPRITE) --format $(MKBOXART_FMT) $(MKBOXART_DITHER) --compress 3 -o $(dir $@) "$<"

# Compact ROM-only screensaver catalog: SS01 + 5-byte records (code[4],
# type ASCII 2 or 4, only assets displayed by the marquee). Generate from actual baked sprite outputs, not SD paths.
# LITE emits a valid header-only catalog; its screensaver stays inactive.
$(FILESYSTEM_DIR)/screensaver.idx: $(BOXART_SPRITES) .FORCE
	@mkdir -p $(FILESYSTEM_DIR)
	@if [ -z "$(ROM_DESCRIPTIONS)" ]; then rm -f $(FILESYSTEM_DIR)/descriptions.bin; fi
	@rm -f "$(FILESYSTEM_DIR)/PixelMplus12-Bold.font64" "$(FILESYSTEM_DIR)/PixelUI.font64"
	@# mkdfs scans the entire build tree, including stale outputs of prior builds.
	@if [ -d "$(FILESYSTEM_DIR)/boxart" ]; then find "$(FILESYSTEM_DIR)/boxart" -type f -name back.sprite -delete; fi
	@printf 'SS01' > "$@.tmp"
	@if [ "$(BAKE_BOXART)" = "1" ]; then \
	  find "$(FILESYSTEM_DIR)/boxart" -type f -name '*.sprite' | LC_ALL=C sort | \
	  awk -F/ 'BEGIN { t["box3d.sprite"]=2; t["cart3d.sprite"]=4 } length($$(NF-1)) == 4 && $$NF in t { printf "%s%d", $$(NF-1), t[$$NF] }' >> "$@.tmp"; \
	fi
	@mv "$@.tmp" "$@"

# FLAC is an on-demand module, never resident while browsing.
N64_ROM_DSOCOMPRESS=0
DSO_CFLAGS+=-fno-lto -Os -Wno-unused-function
$(FILESYSTEM_DIR)/lnr_flac.dso: $(BUILD_DIR)/menu/flac_codec.o
$(FILESYSTEM_DIR)/lnr_ss.dso: $(BUILD_DIR)/menu/views/session_module.o
$(BUILD_DIR)/$(PROJECT_NAME).externs: $(FILESYSTEM_DIR)/lnr_flac.dso $(FILESYSTEM_DIR)/lnr_ss.dso
$(BUILD_DIR)/$(PROJECT_NAME).elf: $(BUILD_DIR)/$(PROJECT_NAME).externs
$(BUILD_DIR)/$(PROJECT_NAME).msym: $(BUILD_DIR)/$(PROJECT_NAME).elf $(BUILD_DIR)/$(PROJECT_NAME).externs
$(PROJECT_NAME).z64: $(BUILD_DIR)/$(PROJECT_NAME).msym
$(BUILD_DIR)/$(PROJECT_NAME).dfs: $(FILESYSTEM) $(ROM_DESCRIPTIONS) $(FILESYSTEM_DIR)/lnr_flac.dso $(FILESYSTEM_DIR)/lnr_ss.dso

$(BUILD_DIR)/menu/views/credits.o: .FORCE
ifeq ($(MENU_VERSION),v1.5.2)
$(BUILD_DIR)/menu/views/credits.o: FLAGS+=-DLNR_STABLE
endif
$(BUILD_DIR)/menu/views/credits.o: FLAGS+=-DMENU_VERSION=\"$(MENU_VERSION)\" -DBUILD_TIMESTAMP=\"$(BUILD_TIMESTAMP)\" -DLIBDRAGON_VERSION=\"$(LIBDRAGON_VERSION)\" -DMENU_BASE_VERSION=\"$(MENU_BASE_VERSION)\"

$(BUILD_DIR)/$(PROJECT_NAME).elf: $(OBJS)

disassembly: $(BUILD_DIR)/$(PROJECT_NAME).elf
	@$(N64_OBJDUMP) -S $< > $(BUILD_DIR)/$(PROJECT_NAME).lst
.PHONY: disassembly

$(PROJECT_NAME).z64: N64_ROM_TITLE=$(PROJECT_NAME)
$(PROJECT_NAME).z64: $(BUILD_DIR)/$(PROJECT_NAME).dfs

$(@info $(shell mkdir -p ./$(OUTPUT_DIR) &> /dev/null))

$(OUTPUT_DIR)/$(PROJECT_NAME).n64: $(PROJECT_NAME).z64
	@mv $< $@

64drive: $(OUTPUT_DIR)/$(PROJECT_NAME).n64
	@cp $< $(OUTPUT_DIR)/menu.bin
.PHONY: 64drive

ed64: $(OUTPUT_DIR)/$(PROJECT_NAME).n64
	@cp $< $(OUTPUT_DIR)/OS64.v64
.PHONY: ed64

ed64-clone: $(OUTPUT_DIR)/$(PROJECT_NAME).n64
	@cp $< $(OUTPUT_DIR)/OS64P.v64
.PHONY: ed64-clone

sc64: $(OUTPUT_DIR)/$(PROJECT_NAME).n64
	@cp $< $(OUTPUT_DIR)/sc64menu.n64
.PHONY: sc64

all: $(OUTPUT_DIR)/$(PROJECT_NAME).n64 64drive ed64 ed64-clone sc64 $(GRID_SFX_FILES)
.PHONY: all

clean:
	@rm -f ./$(FILESYSTEM) $(FILESYSTEM_DIR)/descriptions.bin
	@find ./$(FILESYSTEM_DIR) -type d -empty -delete
	@rm -rf ./$(BUILD_DIR) ./$(OUTPUT_DIR)
.PHONY: clean

format:
	@find ./$(SOURCE_DIR) \
		-path \./$(SOURCE_DIR)/libs -prune \
		-o -iname *.c -print \
		-o -iname *.h -print \
		| xargs clang-format -i

deploy: $(OUTPUT_DIR)/sc64menu.n64
	~/.local/bin/sc64deployer upload $<
.PHONY: deploy

run: $(OUTPUT_DIR)/$(PROJECT_NAME).n64
ifeq ($(OS),Windows_NT)
	./localdeploy.bat
else
	./remotedeploy.sh
endif
.PHONY: run

run-debug: $(OUTPUT_DIR)/$(PROJECT_NAME).n64
ifeq ($(OS),Windows_NT)
	./localdeploy.bat /d
else
	./remotedeploy.sh -d
endif
.PHONY: run-debug

run-debug-reboot: $(OUTPUT_DIR)/$(PROJECT_NAME).n64
ifeq ($(OS),Windows_NT)
	./localdeploy.bat /dr
else
	./remotedeploy.sh -dr
endif
.PHONY: run-debug-reboot

run-debug-upload: $(OUTPUT_DIR)/$(PROJECT_NAME).n64
ifeq ($(OS),Windows_NT)
	./localdeploy.bat /dur
else
	./remotedeploy.sh -dur
endif
.PHONY: run-debug-upload

# test:
#   TODO: run tests

.FORCE:

-include $(DEPS)
