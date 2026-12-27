TITLE := Peppy Store
VERSION := 01.16
TITLE_ID := BREW00001
CONTENT_ID := IV0000-BREW00001_00-ORBISSTORE000001

# Orbis Store native UI: graphics + DualShock 4 input.
LIBS := -lc -lkernel -lc++ -lSceSysmodule -lSceVideoOut -lScePad -lSceUserService -lSceNet -lSceNetCtl -lSceSsl -lSceHttp -lSceAppInstUtil -lSceBgft -lSceAudioOut

TOOLCHAIN := $(OO_PS4_TOOLCHAIN)
PROJDIR := source
INTDIR := build

CPPFILES := boot_test.cpp downloads.cpp install.cpp pkg_server.cpp goldhen_bridge.cpp music.cpp ftp_receiver.cpp user_catalog.cpp hub_client.cpp
OBJS := $(CPPFILES:%.cpp=$(INTDIR)/%.o)
MUSIC_ASSETS := assets/music/fight.wav assets/music/acendaofarol.wav

CXXFLAGS := --target=x86_64-pc-freebsd12-elf -O2 -fPIC -funwind-tables -c -isysroot $(TOOLCHAIN) -isystem $(TOOLCHAIN)/include -isystem $(TOOLCHAIN)/include/c++/v1
LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x --eh-frame-hdr -L$(TOOLCHAIN)/lib $(LIBS) $(TOOLCHAIN)/lib/crt1.o

UNAME_S := $(shell uname -s)
ifeq ($(UNAME_S),Linux)
 CXX := clang++
 LD := ld.lld
 CDIR := linux
endif
ifeq ($(UNAME_S),Darwin)
 CXX := /usr/local/opt/llvm/bin/clang++
 LD := /usr/local/opt/llvm/bin/ld.lld
 CDIR := macos
endif

all: $(CONTENT_ID).pkg

$(CONTENT_ID).pkg: pkg.gp4
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core pkg_build $< .

pkg.gp4: eboot.bin sce_sys/about/right.sprx sce_sys/param.sfo sce_sys/icon0.png assets/FONT_LICENSE.txt assets/GOLDHEN_SDK_LICENSE.txt catalog.json $(MUSIC_ASSETS) scripts/normalize-gp4.py
	$(TOOLCHAIN)/bin/$(CDIR)/create-gp4 -out $@ --content-id=$(CONTENT_ID) --files "$(filter-out scripts/normalize-gp4.py,$^)"
	python3 scripts/normalize-gp4.py $@

sce_sys/param.sfo: Makefile
	mkdir -p sce_sys
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_new $@
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ APP_TYPE --type Integer --maxsize 4 --value 1
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ APP_VER --type Utf8 --maxsize 8 --value '$(VERSION)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ CATEGORY --type Utf8 --maxsize 4 --value 'gd'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ CONTENT_ID --type Utf8 --maxsize 48 --value '$(CONTENT_ID)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ TITLE --type Utf8 --maxsize 128 --value '$(TITLE)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ TITLE_ID --type Utf8 --maxsize 12 --value '$(TITLE_ID)'
	$(TOOLCHAIN)/bin/$(CDIR)/PkgTool.Core sfo_setentry $@ VERSION --type Utf8 --maxsize 8 --value '$(VERSION)'

eboot.bin: $(OBJS)
	$(LD) $(OBJS) -o $(INTDIR)/orbis-store.elf $(LDFLAGS)
	$(TOOLCHAIN)/bin/$(CDIR)/create-fself -in=$(INTDIR)/orbis-store.elf -out=$(INTDIR)/orbis-store.oelf --eboot eboot.bin --paid 0x3800000000000011 --authinfo 000000000000000000000000001C004000FF000000000080000000000000000000000000000000000000008000400040000000000000008000000000000000080040FFFF000000F000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000

ui_assets.h: ../peppy-icon0-1.png scripts/generate-ui-assets.py
	python3 scripts/generate-ui-assets.py --icon ../peppy-icon0-1.png --output $@

ui_catalog.h: catalog.json scripts/generate-catalog.py archive_sources.json scripts/archive_policy.py
	python3 scripts/generate-catalog.py --catalog catalog.json --output $@

$(MUSIC_ASSETS): ../fight-ps4.mp3 ../acendaofarol-ps4.mp3 scripts/prepare-music.py
	python3 scripts/prepare-music.py --repo-root .. --output assets/music

# Both tracks are prepared together; serialize the packaging prerequisites.
.NOTPARALLEL: pkg.gp4

$(INTDIR)/boot_test.o: peppy_five_view.h peppy_five_data.h ui_assets.h ui_catalog.h catalog_search.h downloads.h download_meter.h install.h music.h ftp_receiver.h store_extensions.h user_catalog.h user_pkg_header.h hub_client.h peppy_hub_config.h
archive_sources.h: archive_sources.json scripts/archive_policy.py
	python3 scripts/archive_policy.py --policy archive_sources.json --output $@

$(INTDIR)/downloads.o: downloads.h pkg_zone_source.h package_limits.h mediafire_source.h archive_sources.h http_range.h parallel_download.h stream_download.h download_buffers.h user_pkg_header.h
$(INTDIR)/install.o: install.h pkg_server.h package_limits.h
$(INTDIR)/pkg_server.o: pkg_server.h
$(INTDIR)/music.o: music.h
$(INTDIR)/ftp_receiver.o: ftp_receiver.h user_pkg_header.h package_limits.h
$(INTDIR)/goldhen_bridge.o: third_party/goldhen/GoldHEN.h
$(INTDIR)/user_catalog.o: user_catalog.h user_pkg_header.h package_limits.h
$(INTDIR)/hub_client.o: hub_client.h pkg_zone_source.h hub_json.h hub_saved_login.h user_catalog.h user_pkg_header.h peppy_hub_config.h archive_sources.h mediafire_source.h http_range.h

$(INTDIR)/%.o: %.cpp
	mkdir -p $(INTDIR)
	$(CXX) $(CXXFLAGS) -o $@ $<

clean:
	rm -rf $(INTDIR) eboot.bin pkg.gp4 sce_sys/param.sfo ui_assets.h ui_catalog.h $(MUSIC_ASSETS) $(CONTENT_ID).pkg

.PHONY: all clean
