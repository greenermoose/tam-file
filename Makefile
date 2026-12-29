# tam-file: a pure C17 terminal file manager for Tamlinux.
# Plain Make; no other build system.
#
#   make            build build/tam-file
#   make test       unit tests and command-line tests
#   make sanitize   the same tests built with ASan and UBSan
#   make install    install to PREFIX (default $HOME/.local)
#   make uninstall  remove what install put there
#   make clean      remove build/

LUA ?= lua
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

PREFIX ?= $(HOME)/.local
BINDIR ?= $(PREFIX)/bin
B ?= build
PKG_CONFIG ?= pkg-config
VERSION := $(shell tr -d '[:space:]' < VERSION)

# libtam and its terminal interface, libtam-tui, linked statically.
LIBTAM_MIN = 0.53.0
export PKG_CONFIG_PATH := $(HOME)/.local/lib/pkgconfig$(if $(PKG_CONFIG_PATH),:$(PKG_CONFIG_PATH))
ifeq ($(filter clean _clean uninstall _uninstall,$(MAKECMDGOALS)),)
LIBTAM_OK := $(shell $(PKG_CONFIG) --atleast-version=$(LIBTAM_MIN) libtam-tui 2>/dev/null && echo yes)
ifeq ($(LIBTAM_OK),)
$(error tam-file needs libtam $(LIBTAM_MIN) or later; install it, or add its pkg-config directory to PKG_CONFIG_PATH)
endif
LIBTAM_CFLAGS := $(shell $(PKG_CONFIG) --cflags libtam-tui)
LIBTAM_LIBS := $(shell $(PKG_CONFIG) --libs libtam-tui)
# Relink when an installed static library changes.
LIBTAM_ARCHIVES := $(shell $(PKG_CONFIG) --variable=archives libtam-tui)
endif

CFLAGS ?= -O2 -g
override CFLAGS += -std=c17 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wvla \
	-D_POSIX_C_SOURCE=200809L -D_XOPEN_SOURCE=700 -DTAM_FILE_VERSION='"$(VERSION)"' \
	-Isrc $(LIBTAM_CFLAGS) -ffile-prefix-map=$(CURDIR)=. -MMD -MP

CORE_SRCS = src/config.c src/ui.c src/browser.c src/preview.c src/binds.c \
	src/opener.c src/ops.c src/trash.c
CORE_OBJS = $(patsubst src/%.c,$(B)/%.o,$(CORE_SRCS))
MAIN_OBJ = $(B)/main.o
TEST_NAMES = test_config test_browser test_preview test_ui test_binds test_ops \
	test_trash
TEST_BINS = $(addprefix $(B)/tests/,$(TEST_NAMES))
PTY_TEST = $(B)/tests/test_pty

.PHONY: all _all check _check test sanitize _sanitize install _install uninstall _uninstall clean _clean

all:
	+@$(RUN_SESSION) "tam-file: all" $(MAKE) --no-print-directory _all

_all:
	+@$(RUN_STAGE) "Build tam-file" $(MAKE) $(PAR) --no-print-directory $(B)/tam-file

# These two print the version.
$(addprefix $(B)/,main.o ui.o): VERSION

$(B)/%.o: src/%.c Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/tam-file: $(MAIN_OBJ) $(CORE_OBJS) $(LIBTAM_ARCHIVES)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(MAIN_OBJ) $(CORE_OBJS) $(LIBTAM_LIBS)

$(B)/tests/%: tests/%.c $(CORE_OBJS) $(LIBTAM_ARCHIVES)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(CORE_OBJS) $(LIBTAM_LIBS)

# Run every test against the build in $(B).
check:
	+@$(RUN_SESSION) "tam-file: check" $(MAKE) --no-print-directory _check

_check:
	+@$(RUN_STAGE) "Build tam-file and tests" $(MAKE) $(PAR) --no-print-directory $(B)/tam-file $(TEST_BINS) $(PTY_TEST)
	@$(RUN_EACH) "Unit tests" $(TEST_BINS)
	@$(RUN_STAGE) "CLI tests" env TAM_FILE_SANITIZE="$(TAM_FILE_SANITIZE)" sh tests/cli.sh "$(B)/tam-file" "$(VERSION)"
	@$(RUN_STAGE) "Pseudo-terminal test" $(PTY_TEST) "$(B)/tam-file"
ifneq ($(TAM_FILE_SANITIZE),1)
	@$(RUN_STAGE) "readelf regression" sh tests/readelf_regression.sh "$(B)/tam-file" "$(VERSION)"
endif

test:
	+@$(RUN_SESSION) "tam-file: test" $(MAKE) --no-print-directory _check

SAN = $(B)/sanitize
sanitize:
	+@$(RUN_SESSION) "tam-file: sanitize" $(MAKE) --no-print-directory _sanitize

_sanitize:
	+@$(MAKE) --no-print-directory B=$(SAN) \
		CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" \
		LDFLAGS="-fsanitize=address,undefined" \
		TAM_FILE_SANITIZE=1 _check

install:
	+@$(RUN_SESSION) "tam-file: install" $(MAKE) --no-print-directory _install

_install:
	+@$(RUN_STAGE) "Build tam-file" $(MAKE) $(PAR) --no-print-directory $(B)/tam-file
	@$(RUN_STAGE) "Install tam-file" install -Dm755 $(B)/tam-file $(DESTDIR)$(BINDIR)/tam-file

uninstall:
	+@$(RUN_SESSION) "tam-file: uninstall" $(MAKE) --no-print-directory _uninstall

_uninstall:
	@$(RUN_STAGE) "Uninstall tam-file" rm -f $(DESTDIR)$(BINDIR)/tam-file

clean:
	+@$(RUN_SESSION) "tam-file: clean" $(MAKE) --no-print-directory _clean

_clean:
	@$(RUN_STAGE) "Remove build output" rm -rf build

-include $(MAIN_OBJ:.o=.d) $(CORE_OBJS:.o=.d)
