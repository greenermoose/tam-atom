# tam-atom: the Tamlinux widget toolkit. Plain Make; no other build system.
#
#   make            build the library, demo and playpen programs
#   make playpen    build the runnable programs under playpen/
#   make test       unit tests, the dependency check, then the headless check
#   make soak       long random scrolling runs (tests/test_scroll.c)
#   make sanitize   build in build/sanitize with ASan and UBSan, run the tests
#   make plain      build in build/plain without SSE2, run the tests
#   make bench      time drawing offscreen (perf/README-perf)
#   make install    install headers, library and .pc to PREFIX ($HOME/.local)
#   make uninstall  remove what install put there
#   make clean      remove build/
#
# The only dependencies are the C library and libtam, linked statically
# from LIBTAM_PREFIX (arch/dependencies.md). No pkg-config, no
# wayland-scanner: the Wayland messages are libtam's.

PREFIX ?= $(HOME)/.local
INCLUDEDIR ?= $(PREFIX)/include
LIBDIR ?= $(PREFIX)/lib
PKGCONFIGDIR ?= $(LIBDIR)/pkgconfig
LIBTAM_PREFIX ?= $(HOME)/.local
ifneq ($(wildcard $(LIBTAM_PREFIX)/include/tam.h),)
LIBTAM_INC ?= $(LIBTAM_PREFIX)/include
else
LIBTAM_INC ?= ../libtam/include
endif
ifneq ($(wildcard $(LIBTAM_PREFIX)/lib/libtam.a),)
LIBTAM ?= $(LIBTAM_PREFIX)/lib/libtam.a
else
LIBTAM ?= ../libtam/build/libtam.a
endif
# A tam-pane build for the headless check; skipped when it is missing.
TAM_PANE ?= ../tam-pane/build/tam-pane

# Where objects and binaries go; make sanitize uses build/sanitize.
B ?= build

VERSION := $(shell tr -d '[:space:]' < VERSION)

CFLAGS ?= -O2 -g
override CFLAGS += -std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wvla \
	-D_XOPEN_SOURCE=700 -Iinclude -I$(B)/include -I$(LIBTAM_INC) \
	-ffile-prefix-map=$(CURDIR)=. -MMD -MP
# Compose and dead-key matching: libtam-keymap.a sits beside libtam.a.
LIBTAM_KEYMAP ?= $(dir $(LIBTAM))libtam-keymap.a
LDLIBS = $(LIBTAM_KEYMAP) $(LIBTAM) -lm
# TrueType and filling, and Wayland messages: libatom.a carries these objects,
# so programs built on tam-atom need not name the archives.
LIBTAM_FONT ?= $(dir $(LIBTAM))libtam-font.a
LIBTAM_WIRE ?= $(dir $(LIBTAM))libtam-wire.a
# Only the test and the playpen program of the document view render Markdown.
# The library uses the types in tam_render.h and links nothing from it.
LIBTAM_RENDER ?= $(dir $(LIBTAM))libtam-render.a
$(B)/tests/test_guide: override LDLIBS := $(dir $(LIBTAM))libtam-tui.a $(dir $(LIBTAM))libtam-actions.a $(LDLIBS)
$(B)/tests/test_reader $(B)/playpen/document: override LDLIBS := $(LIBTAM_RENDER) $(LDLIBS)
$(B)/tests/test_reader $(B)/playpen/document: $(LIBTAM_RENDER)

# The layers, bottom up (arch/layers.md). One archive: static linking
# takes only the objects a program uses.
SRCS = \
	src/draw/draw.c \
	src/draw/close.c \
	src/font/font.c src/font/text.c \
	src/theme/theme.c src/theme/tamarack.c \
	src/keys/names.c \
	src/wl/proto.c src/wl/shm.c src/wl/window.c \
	src/ui/app.c src/ui/widget.c src/ui/win.c src/ui/box.c \
	src/ui/label.c src/ui/button.c src/ui/separator.c src/ui/version.c \
	src/ui/scroller.c src/ui/list.c src/ui/table.c src/ui/entry.c \
	src/ui/panes.c src/ui/dialog.c src/ui/guide.c src/ui/popup.c src/ui/frame.c \
	src/ui/canvas.c src/ui/panel_header.c src/ui/reader.c \
	src/ui/status.c src/ui/find_bar.c src/ui/commands.c src/ui/rows.c src/ui/grid.c
OBJS = $(patsubst src/%.c,$(B)/obj/%.o,$(SRCS))
VERSION_H = $(B)/include/atom/version.h

TESTS = $(B)/tests/test_loop $(B)/tests/test_draw \
	$(B)/tests/test_text $(B)/tests/test_theme $(B)/tests/test_keys \
	$(B)/tests/test_wire $(B)/tests/test_ui $(B)/tests/test_frames \
	$(B)/tests/test_scroll $(B)/tests/test_reader $(B)/tests/test_bars $(B)/tests/test_guide \
	$(B)/tests/test_rows $(B)/tests/test_grid

PLAY = orbit-courier palette-lab signal-decoder document
PLAYPEN_BINS = playpen/atom-demo playpen/layer-smoke \
	$(addprefix playpen/,$(PLAY))

LUA ?= lua5.5
TIMING ?= 1
export TIMING

# The timer needs Lua 5.5 with the bit and ffi modules that tam-moon installs.
# Without them, or with "make MAKE_TIMER=", the same stages run without
# progress lines, times, stall checks or the block on sudo and pkexec in tests.
ifneq ($(origin MAKE_TIMER),command line)
MAKE_TIMER  := $(LUA) $(CURDIR)/tools/make-timer.lua
ifneq ($(shell TAM_MAKE_STAGE_WAIT_FILE= $(MAKE_TIMER) wait true >/dev/null 2>&1 && echo yes),yes)
MAKE_TIMER  :=
ifeq ($(MAKELEVEL),0)
$(warning no timing, stall checks or root block: $(LUA) cannot load bit and ffi; install tam-moon)
endif
endif
endif
RUN_SESSION  = $(if $(MAKE_TIMER),$(MAKE_TIMER) session,sh -c 'shift; exec "$$@"' _)
RUN_STAGE    = $(if $(MAKE_TIMER),$(MAKE_TIMER) run,sh -c 'shift; exec "$$@"' _)
RUN_EACH     = $(if $(MAKE_TIMER),$(MAKE_TIMER) each,sh -c 'shift; for c; do sh -c "$$c" || exit 1; done' _)
# Build stages use every CPU, or share the jobs of an outer "make -j".
JOBS        ?= $(shell nproc)
PAR          = $(if $(findstring jobserver,$(MAKEFLAGS)),,-j$(JOBS))

all:
	+@$(RUN_SESSION) "tam-atom: all" $(MAKE) --no-print-directory _all

_all:
	+@$(RUN_STAGE) "Build libatom" $(MAKE) $(PAR) --no-print-directory $(B)/libatom.a $(B)/tam-atom.pc
	+@$(RUN_STAGE) "Build playpen" $(MAKE) $(PAR) --no-print-directory $(PLAYPEN_BINS)

playpen:
	+@$(RUN_SESSION) "tam-atom: playpen" $(MAKE) --no-print-directory _playpen

_playpen:
	+@$(RUN_STAGE) "Build playpen" $(MAKE) $(PAR) --no-print-directory $(PLAYPEN_BINS)

playpen/atom-demo: $(B)/atom-demo
	cp $< $@

playpen/layer-smoke: $(B)/layer-smoke
	cp $< $@

$(addprefix $(B)/playpen/,$(PLAY)): $(B)/playpen/%: playpen/%.c playpen/play.h $(B)/libatom.a $(LIBTAM_KEYMAP) $(LIBTAM)
	@mkdir -p $(B)/playpen
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(B)/libatom.a $(LDLIBS)

$(addprefix playpen/,$(PLAY)): playpen/%: $(B)/playpen/%
	cp $< $@

$(VERSION_H): VERSION
	@mkdir -p $(@D)
	printf '%s\n' '/* Generated from VERSION by make. */' \
		'#ifndef ATOM_VERSION_H' '#define ATOM_VERSION_H' \
		'#define ATOM_VERSION_STRING "$(VERSION)"' '#endif' > $@

# The compiler records which objects include the version header. It must
# exist before the first compile.
$(B)/obj/%.o: src/%.c Makefile | $(VERSION_H)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/libatom.a: $(OBJS) $(LIBTAM_FONT) $(LIBTAM_WIRE)
	rm -rf $@ $(B)/libtam-font $(B)/libtam-wire
	mkdir -p $(B)/libtam-font $(B)/libtam-wire
	cd $(B)/libtam-font && $(AR) x $(abspath $(LIBTAM_FONT))
	cd $(B)/libtam-wire && $(AR) x $(abspath $(LIBTAM_WIRE))
	$(AR) rcs $@ $(OBJS) $(B)/libtam-font/*.o $(B)/libtam-wire/*.o

# Written every time: PREFIX can differ from the last install.
$(B)/tam-atom.pc: FORCE
	@mkdir -p $(@D)
	printf '%s\n' 'prefix=$(PREFIX)' 'includedir=$(INCLUDEDIR)' \
		'libdir=$(LIBDIR)' '' 'Name: tam-atom' \
		'Description: The Tamlinux widget toolkit' \
		'Version: $(VERSION)' 'Requires.private: libtam-keymap libtam' \
		'Cflags: -I$${includedir}' 'Libs: -L$${libdir} -latom -lm' > $@

$(B)/atom-demo: playpen/atom-demo.c $(B)/libatom.a $(LIBTAM_KEYMAP) $(LIBTAM)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ playpen/atom-demo.c $(B)/libatom.a \
		$(LDLIBS)

$(B)/layer-smoke: playpen/layer-smoke.c $(B)/libatom.a $(LIBTAM_KEYMAP) $(LIBTAM)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ playpen/layer-smoke.c $(B)/libatom.a \
		$(LDLIBS)

$(B)/tests/test_%: tests/test_%.c $(B)/libatom.a $(LIBTAM_KEYMAP) $(LIBTAM) tests/check.h tests/peer.h
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Itests -Isrc/ui $(LDFLAGS) -o $@ $< $(B)/libatom.a \
		$(LDLIBS)

$(B)/tests/bench: tests/bench.c $(B)/libatom.a $(LIBTAM_KEYMAP) $(LIBTAM)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -Isrc/ui $(LDFLAGS) -o $@ $< $(B)/libatom.a $(LDLIBS)

bench:
	+@$(RUN_SESSION) "tam-atom: bench" $(MAKE) --no-print-directory _bench

_bench:
	+@$(RUN_STAGE) "Build benchmark" $(MAKE) $(PAR) --no-print-directory $(B)/tests/bench
	@$(RUN_STAGE) "Benchmark" $(B)/tests/bench

test:
	+@$(RUN_SESSION) "tam-atom: test" $(MAKE) --no-print-directory _test

_test:
	+@$(RUN_STAGE) "Build tests and demos" $(MAKE) $(PAR) --no-print-directory $(TESTS) $(B)/atom-demo $(B)/layer-smoke $(B)/playpen/signal-decoder $(B)/playpen/document
	@$(RUN_EACH) "Unit tests" $(TESTS)
	@$(RUN_STAGE) "Version check" sh -c 'test "$$($(B)/atom-demo --version)" = "atom-demo $(VERSION)" || { echo "version: FAILED (atom-demo does not say $(VERSION))"; exit 1; }; echo "version: atom-demo $(VERSION): ok"'
	@$(RUN_STAGE) "Dependency check" sh -c 'sh tests/deps.sh $(B)/atom-demo && sh tests/deps.sh $(B)/layer-smoke'
	@$(RUN_STAGE) "Headless check" sh tests/headless.sh $(B)/atom-demo $(TAM_PANE) $(B)/playpen/signal-decoder $(B)/tests/test_ui $(B)/layer-smoke $(B)/playpen/document

soak:
	+@$(RUN_SESSION) "tam-atom: soak" $(MAKE) --no-print-directory _soak

_soak:
	+@$(RUN_STAGE) "Build test_scroll" $(MAKE) $(PAR) --no-print-directory $(B)/tests/test_scroll
	@$(RUN_STAGE) "Scrolling soak" $(B)/tests/test_scroll --soak

sanitize:
	+@$(RUN_SESSION) "tam-atom: sanitize" $(MAKE) --no-print-directory _sanitize

_sanitize:
	+@$(MAKE) --no-print-directory B=build/sanitize \
		CFLAGS='-O1 -g -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=all' \
		LDFLAGS='-fsanitize=address,undefined' _test

plain:
	+@$(RUN_SESSION) "tam-atom: plain" $(MAKE) --no-print-directory _plain

_plain:
	+@$(MAKE) --no-print-directory B=build/plain \
		CFLAGS='-O2 -g -DATOM_NO_SIMD' _test

install:
	+@$(RUN_SESSION) "tam-atom: install" $(MAKE) --no-print-directory _install

_install:
	+@$(RUN_STAGE) "Build libatom" $(MAKE) $(PAR) --no-print-directory $(B)/libatom.a $(B)/tam-atom.pc $(VERSION_H)
	@$(RUN_STAGE) "Install headers and library" sh -c 'install -d "$(DESTDIR)$(INCLUDEDIR)/atom" && install -m644 include/atom/*.h "$(VERSION_H)" "$(DESTDIR)$(INCLUDEDIR)/atom/" && rm -f "$(DESTDIR)$(INCLUDEDIR)/atom/ttf.h" "$(DESTDIR)$(INCLUDEDIR)/atom/raster.h" "$(DESTDIR)$(INCLUDEDIR)/atom/wire.h" && install -Dm644 "$(B)/libatom.a" "$(DESTDIR)$(LIBDIR)/libatom.a" && install -Dm644 "$(B)/tam-atom.pc" "$(DESTDIR)$(PKGCONFIGDIR)/tam-atom.pc"'

uninstall:
	+@$(RUN_SESSION) "tam-atom: uninstall" $(MAKE) --no-print-directory _uninstall

_uninstall:
	@$(RUN_STAGE) "Uninstall headers and library" sh -c 'rm -rf "$(DESTDIR)$(INCLUDEDIR)/atom" && rm -f "$(DESTDIR)$(LIBDIR)/libatom.a" "$(DESTDIR)$(PKGCONFIGDIR)/tam-atom.pc"'

clean:
	+@$(RUN_SESSION) "tam-atom: clean" $(MAKE) --no-print-directory _clean

_clean:
	@$(RUN_STAGE) "Remove build output" rm -rf build $(PLAYPEN_BINS)

.PHONY: FORCE all _all playpen _playpen bench _bench test _test soak _soak sanitize _sanitize plain _plain install _install uninstall _uninstall clean _clean

-include $(shell find $(B) -name '*.d' 2>/dev/null)
