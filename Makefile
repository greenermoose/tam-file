# tam-file: a pure C17 terminal file manager for Tamlinux.
# Plain Make; no other build system.
#
#   make            build build/tam-file
#   make test       unit tests and command-line tests
#   make sanitize   the same tests built with ASan and UBSan
#   make install    install to PREFIX (default $HOME/.local)
#   make uninstall  remove what install put there
#   make clean      remove build/

PREFIX ?= $(HOME)/.local
BINDIR ?= $(PREFIX)/bin
B ?= build
PKG_CONFIG ?= pkg-config
VERSION := $(shell tr -d '[:space:]' < VERSION)

# libtam, linked statically (it ships only libtam.a). 0.15.0 or later:
# from that version tam.h leaves feature macros to the program.
LIBTAM_MIN = 0.20.7
export PKG_CONFIG_PATH := $(HOME)/.local/lib/pkgconfig$(if $(PKG_CONFIG_PATH),:$(PKG_CONFIG_PATH))
ifeq ($(filter clean uninstall,$(MAKECMDGOALS)),)
LIBTAM_OK := $(shell $(PKG_CONFIG) --atleast-version=$(LIBTAM_MIN) libtam 2>/dev/null && echo yes)
ifeq ($(LIBTAM_OK),)
$(error tam-file needs libtam $(LIBTAM_MIN) or later; install it, or add its pkg-config directory to PKG_CONFIG_PATH)
endif
LIBTAM_CFLAGS := $(shell $(PKG_CONFIG) --cflags libtam)
LIBTAM_LIBS := $(shell $(PKG_CONFIG) --libs libtam)
endif

CFLAGS ?= -O2 -g
override CFLAGS += -std=c17 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wvla \
	-D_POSIX_C_SOURCE=200809L -DTAM_FILE_VERSION='"$(VERSION)"' \
	-Isrc $(LIBTAM_CFLAGS) -ffile-prefix-map=$(CURDIR)=. -MMD -MP

CORE_SRCS = src/config.c src/layout.c src/ui.c src/browser.c
CORE_OBJS = $(patsubst src/%.c,$(B)/%.o,$(CORE_SRCS))
MAIN_OBJ = $(B)/main.o
TEST_NAMES = test_config test_layout test_browser test_ui
TEST_BINS = $(addprefix $(B)/tests/,$(TEST_NAMES))

.PHONY: all check test sanitize install uninstall clean

all: $(B)/tam-file

$(B)/%.o: src/%.c VERSION Makefile
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) -c -o $@ $<

$(B)/tam-file: $(MAIN_OBJ) $(CORE_OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(MAIN_OBJ) $(CORE_OBJS) $(LIBTAM_LIBS)

$(B)/tests/%: tests/%.c $(CORE_OBJS)
	@mkdir -p $(@D)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $< $(CORE_OBJS) $(LIBTAM_LIBS)

# Run every test against the build in $(B).
check: $(B)/tam-file $(TEST_BINS)
	@for t in $(TEST_BINS); do echo "Running $$t"; "$$t" || exit 1; done
	@TAM_FILE_SANITIZE="$(TAM_FILE_SANITIZE)" sh tests/cli.sh "$(B)/tam-file" "$(VERSION)"

test: check

SAN = $(B)/sanitize
sanitize:
	$(MAKE) B=$(SAN) \
		CFLAGS="-O1 -g -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" \
		LDFLAGS="-fsanitize=address,undefined" \
		TAM_FILE_SANITIZE=1 check

install: $(B)/tam-file
	install -Dm755 $(B)/tam-file $(DESTDIR)$(BINDIR)/tam-file

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/tam-file

clean:
	rm -rf build

-include $(MAIN_OBJ:.o=.d) $(CORE_OBJS:.o=.d)
