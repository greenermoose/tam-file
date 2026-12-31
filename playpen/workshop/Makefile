export PKG_CONFIG_PATH := $(HOME)/.local/lib/pkgconfig:$(PKG_CONFIG_PATH)
DOCK := $(shell command -v tam-dock)
FLAGS = $(shell pkg-config --cflags --libs tam-atom libtam-tui) -ltam-render -ltam -lm

viewer: viewer.c samples.h Makefile
	test -x "$(DOCK)"
	$(CC) -std=c17 -Wall -Wextra -Werror -O2 -g -DDOCK='"$(DOCK)"' viewer.c $(FLAGS) -o $@

.PHONY: run check clean
run: viewer
	TAM_WORKSHOP_PATH="$(CURDIR)" tam-workshop files
check: viewer
	tam-workshop check "$(CURDIR)/files"
	@for d in "$(CURDIR)"/files/*/; do tam-workshop-showcase check "$$d" || exit 1; done
	./viewer check
clean:
	$(RM) viewer
