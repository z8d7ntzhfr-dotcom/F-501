TOOLCHAIN ?= $(OO_PS4_TOOLCHAIN)
PKGDIR    := pkg
INTDIR    := build

TITLE_ID   := F50100205
CONTENT_ID := IV0000-F50100205_00-F501MODHUB000205
PAID       := 0x3800000000000011

BINDIR       := $(TOOLCHAIN)/bin/linux
CC           := clang++
LD           := ld.lld
CREATE_FSELF := $(BINDIR)/create-fself
PKG_TOOL     := $(BINDIR)/PkgTool.Core

CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables \
	-isystem $(TOOLCHAIN)/include -isystem $(TOOLCHAIN)/include/c++/v1 \
	-isystem $(TOOLCHAIN)/include/SDL2 -std=gnu++20 -D_GNU_SOURCE \
	-D_LIBCPP_HAS_NO_LOCALIZATION -O2 -Wall

LDFLAGS := -m elf_x86_64 -pie --script $(TOOLCHAIN)/link.x \
	--eh-frame-hdr -L$(TOOLCHAIN)/lib \
	$(TOOLCHAIN)/lib/crt1.o \
	-lSceVideoOut -lScePad -lSceSysmodule -lSceUserService \
	-lSceSystemService -lSceAudioOut -lSDL2 \
	-lc++ -lc -lkernel

SRCS := src/main.cpp src/converter.cpp
OBJS := $(patsubst src/%.cpp,$(INTDIR)/%.o,$(SRCS))

all: $(INTDIR)/eboot.bin

$(INTDIR)/%.o: src/%.cpp
	@mkdir -p $(INTDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(INTDIR)/eboot.bin: $(OBJS)
	$(LD) $(OBJS) -o $(INTDIR)/eboot.elf $(LDFLAGS)
	cd $(INTDIR) && $(CREATE_FSELF) -in=eboot.elf --eboot "eboot.bin" --paid $(PAID)
	test -s $(INTDIR)/eboot.bin

pkg: $(INTDIR)/eboot.bin
	@mkdir -p $(PKGDIR)/sce_sys $(PKGDIR)/assets $(PKGDIR)/presets
	$(PKG_TOOL) sfo_new $(PKGDIR)/sce_sys/param.sfo
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo APP_TYPE --type Integer --maxsize 4 --value 1
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo APP_VER --type Utf8 --maxsize 8 --value "02.05"
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo ATTRIBUTE --type Integer --maxsize 4 --value 0
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo CATEGORY --type Utf8 --maxsize 4 --value "gd"
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo CONTENT_ID --type Utf8 --maxsize 48 --value "$(CONTENT_ID)"
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo PARENTAL_LEVEL --type Integer --maxsize 4 --value 1
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo SYSTEM_VER --type Integer --maxsize 4 --value 0
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo TITLE --type Utf8 --maxsize 128 --value "F-501 Mod Hub"
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo TITLE_ID --type Utf8 --maxsize 12 --value "$(TITLE_ID)"
	$(PKG_TOOL) sfo_setentry $(PKGDIR)/sce_sys/param.sfo VERSION --type Utf8 --maxsize 8 --value "02.05"
	cp $(INTDIR)/eboot.bin $(PKGDIR)/eboot.bin
	@RS=$$(find $(TOOLCHAIN) -name right.sprx 2>/dev/null | head -n 1); \
	if [ -n "$$RS" ]; then mkdir -p $(PKGDIR)/sce_sys/about; cp "$$RS" $(PKGDIR)/sce_sys/about/right.sprx; fi
	cd $(PKGDIR) && \
	{ \
		echo '<?xml version="1.0" encoding="utf-8"?>'; \
		echo '<psproject fmt="gp4" version="1000">'; \
		echo '  <volume>'; \
		echo '    <volume_type>pkg_ps4_app</volume_type>'; \
		echo '    <volume_id>IV0000-F50100205_00-F501MODHUB000205</volume_id>'; \
		echo '    <package_size>0</package_size>'; \
		echo '    <chunks />'; \
		echo '  </volume>'; \
		echo '  <files img_no="0">'; \
		for f in $$(find eboot.bin sce_sys assets presets -type f 2>/dev/null | sort); do \
			echo "    <file orig_path=\"$$f\" targ_path=\"$$f\" />"; \
		done; \
		echo '  </files>'; \
		echo '  <rootdir>'; \
		echo '    <dir targ_name="sce_sys" />'; \
		echo '    <dir targ_name="assets" />'; \
		echo '    <dir targ_name="presets" />'; \
		echo '  </rootdir>'; \
		echo '</psproject>'; \
	} > pkg.gp4 && \
	$(PKG_TOOL) pkg_build pkg.gp4 .

clean:
	rm -rf $(INTDIR) $(PKGDIR)/eboot.bin $(PKGDIR)/pkg.gp4 $(PKGDIR)/*.pkg

.PHONY: all pkg clean
