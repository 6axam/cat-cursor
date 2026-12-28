PREFIX ?= /usr
PKGS = gtk4-layer-shell-0 gtk4
CXXFLAGS ?= -O2
compile = $(CXX) $(CPPFLAGS) $(CXXFLAGS) -Wall -Wextra -std=c++17 $(shell pkg-config --cflags $(PKGS)) $< $(LDFLAGS) $(shell pkg-config --libs $(PKGS)) -o $@

cat-cursor: main.cpp motion.h draw.h input.h reactions.h
	$(compile)

test-motion: test.cpp motion.h draw.h input.h reactions.h
	$(compile)

check: test-motion cat-cursor
	./test-motion
	./cat-cursor --help
	! ./cat-cursor --size 0
	! ./cat-cursor --style invalid

install: cat-cursor
	install -Dm755 cat-cursor $(DESTDIR)$(PREFIX)/bin/cat-cursor
	install -Dm644 cat-cursor.desktop $(DESTDIR)$(PREFIX)/share/applications/cat-cursor.desktop

clean:
	rm -f cat-cursor test-motion

.PHONY: check install clean
