# Recipes start with ">" instead of a Tab, so this file survives copy/paste on a phone.
.RECIPEPREFIX := >

TOOLCHAIN ?= $(OO_PS4_TOOLCHAIN)

PKGDIR := pkg
INTDIR := build

TITLE_ID   := FHUB00205
CONTENT_ID := IV0000-FHUB00205_00-F501MODHUB000205
PAID       := 0x3800000000000011

BINDIR       := $(TOOLCHAIN)/bin/linux
CC           := clang++
LD           := ld.lld
CREATE_FSELF := $(BINDIR)/create-fself
CREATE_GP4   := $(BINDIR)/create-gp4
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

SFO := $(PKGDIR)/sce_sys/param.sfo

all: $(INTDIR)/eboot.bin

$(INTDIR)/%.o: src/%.cpp
> @mkdir -p $(INTDIR)
> $(CC) $(CFLAGS) -c $< -o $@

$(INTDIR)/eboot.bin: $(OBJS)
> $(LD) $(OBJS) -o $(INTDIR)/eboot.elf $(LDFLAGS)
> cd $(INTDIR) && $(CREATE_FSELF) -in=eboot.elf --eboot "eboot.bin" --paid $(PAID)
> test -s $(INTDIR)/eboot.bin

pkg: $(INTDIR)/eboot.bin
> @mkdir -p $(PKGDIR)/sce_sys $(PKGDIR)/assets $(PKGDIR)/presets
> rm -f $(SFO)
> $(PKG_TOOL) sfo_new $(SFO)
> $(PKG_TOOL) sfo_setentry $(SFO) APP_TYPE --type Integer --maxsize 4 --value 1
> $(PKG_TOOL) sfo_setentry $(SFO) APP_VER --type Utf8 --maxsize 8 --value "02.05"
> $(PKG_TOOL) sfo_setentry $(SFO) ATTRIBUTE --type Integer --maxsize 4 --value 0
> $(PKG_TOOL) sfo_setentry $(SFO) CATEGORY --type Utf8 --maxsize 4 --value "gd"
> $(PKG_TOOL) sfo_setentry $(SFO) CONTENT_ID --type Utf8 --maxsize 48 --value "$(CONTENT_ID)"
> $(PKG_TOOL) sfo_setentry $(SFO) DOWNLOAD_DATA_SIZE --type Integer --maxsize 4 --value 0
> $(PKG_TOOL) sfo_setentry $(SFO) FORMAT --type Utf8 --maxsize 4 --value "obs"
> $(PKG_TOOL) sfo_setentry $(SFO) PARENTAL_LEVEL --type Integer --maxsize 4 --value 1
> $(PKG_TOOL) sfo_setentry $(SFO) SYSTEM_VER --type Integer --maxsize 4 --value 0
> $(PKG_TOOL) sfo_setentry $(SFO) TITLE --type Utf8 --maxsize 128 --value "F-501 Mod Hub"
> $(PKG_TOOL) sfo_setentry $(SFO) TITLE_ID --type Utf8 --maxsize 12 --value "$(TITLE_ID)"
> $(PKG_TOOL) sfo_setentry $(SFO) VERSION --type Utf8 --maxsize 8 --value "02.05"
> @echo "== param.sfo strings =="; strings -n 3 $(SFO) | head -40
> cp $(INTDIR)/eboot.bin $(PKGDIR)/eboot.bin
> @RS=$$(find $(TOOLCHAIN) -name right.sprx 2>/dev/null | head -n 1); \
> if [ -n "$$RS" ]; then mkdir -p $(PKGDIR)/sce_sys/about; cp "$$RS" $(PKGDIR)/sce_sys/about/right.sprx; else echo "note: right.sprx not found"; fi
> @for M in libc.prx libSceFios2.prx; do \
> F=$$(find $(TOOLCHAIN) -name "$$M" 2>/dev/null | head -n 1); \
> if [ -n "$$F" ]; then mkdir -p $(PKGDIR)/sce_module; cp "$$F" $(PKGDIR)/sce_module/; echo "added $$M from $$F"; else echo "WARNING: $$M not found in toolchain"; fi; \
> done
> cd $(PKGDIR) && \
> FILES=$$(find eboot.bin sce_sys assets presets sce_module -type f 2>/dev/null | sort | tr '\n' ' ') && \
> echo "gp4 files: $$FILES" && \
> $(CREATE_GP4) -out pkg.gp4 -content-id $(CONTENT_ID) -files "$$FILES" && \
> python3 -c 'import os, xml.etree.ElementTree as ET; t=ET.parse("pkg.gp4"); r=t.getroot(); rd=r.find("rootdir"); existing={d.attrib.get("targ_name") for d in rd.findall("dir")}; [ET.SubElement(rd,"dir",{"targ_name":d}) for d in ["sce_sys","assets","presets","sce_module"] if d not in existing and os.path.isdir(d)]; t.write("pkg.gp4",encoding="utf-8",xml_declaration=True)' && \
> cat pkg.gp4 && \
> $(PKG_TOOL) pkg_build pkg.gp4 .

clean:
> rm -rf $(INTDIR) $(PKGDIR)/eboot.bin $(PKGDIR)/pkg.gp4 $(PKGDIR)/*.pkg $(PKGDIR)/sce_module

.PHONY: all pkg clean
