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
	FILES=$$(find eboot.bin sce_sys assets presets -type f 2>/dev/null | sort | tr '\n' ' ') && \
	echo "gp4 files: $$FILES" && \
	$(CREATE_GP4) -out pkg.gp4 -content-id $(CONTENT_ID) -files "$$FILES" && \
	python3 -c 'import xml.etree.ElementTree as ET; tree=ET.parse("pkg.gp4"); root=tree.getroot(); rd=root.find("rootdir"); dirs={d.attrib.get("targ_name"):d for d in rd.findall("dir")}; sce=dirs.get("sce_sys") or ET.SubElement(rd,"dir",{"targ_name":"sce_sys"}); [rd.remove(f) for f in list(rd.findall("file")) if f.attrib.get("targ_path","").startswith("sce_sys/")]; [sce.append(ET.Element("file",{"orig_path":p,"targ_path":p.split("sce_sys/",1)[1]})) for p in ["sce_sys/param.sfo","sce_sys/icon0.png","sce_sys/about/right.sprx"] if __import__("os").path.exists(p) and not any(x.attrib.get("orig_path")==p for x in sce.findall("file"))]; tree.write("pkg.gp4",encoding="utf-8",xml_declaration=True)' && \
	$(PKG_TOOL) pkg_build pkg.gp4 .

clean:
	rm -rf $(INTDIR) $(PKGDIR)/eboot.bin $(PKGDIR)/pkg.gp4 $(PKGDIR)/*.pkg

.PHONY: all pkg clean
