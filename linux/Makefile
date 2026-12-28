PREFIX ?= /usr
PKGS = libpulse-mainloop-glib gtk4-layer-shell-0 gtk4 epoxy
CXXFLAGS ?= -O2
compile = $(CXX) $(CPPFLAGS) $(CXXFLAGS) -Wall -Wextra -std=c++17 $(shell pkg-config --cflags $(PKGS)) $< $(LDFLAGS) $(shell pkg-config --libs $(PKGS)) -o $@
HEADERS = math3d.h pose.h rig.h follower.h renderer.h effects.h pictures.h shader.inc

cat-cursor: main.cpp input.h settings.h volume.h yarn.h $(HEADERS)
	$(compile)

shader.inc: cat.frag
	@{ echo 'R"GLSL('; cat $<; echo ')GLSL"'; } >$@

preview: preview.cpp $(HEADERS)
	$(compile)

test-motion: test.cpp $(HEADERS)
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
	rm -f cat-cursor test-motion preview shader.inc scroll.so studio-preview.so studio-styles

.PHONY: check install clean

scroll.so: scroll.cpp
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -fPIC -shared -fno-gnu-unique -std=c++23 $(shell pkg-config --cflags hyprland) $< $(LDFLAGS) -o $@

install-scroll: scroll.so
	install -Dm755 scroll.so $(DESTDIR)$(PREFIX)/lib/cat-cursor/scroll.so
.PHONY: install-scroll

# Local Omarchy Studio. Keep desktop integration out of the system-wide package.
studio-preview.so: studio_preview.cpp settings.h $(HEADERS)
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -shared -fPIC $< $(LDFLAGS) $(shell pkg-config --cflags --libs cairo epoxy glib-2.0) -o $@

studio-styles: studio_styles.cpp rig.h pose.h math3d.h
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 $< $(LDFLAGS) -o $@

install-local-studio: studio-preview.so studio-styles
	install -d $(HOME)/.local/share/cat-cursor/Languages $(HOME)/.local/bin
	install -m644 ../Languages/*.json $(HOME)/.local/share/cat-cursor/Languages/
	install -m644 pictures.py languages.py $(HOME)/.local/bin/
	install -Dm755 studio.py $(HOME)/.local/bin/cat-cursor-studio
	install -Dm755 studio-preview.so $(HOME)/.local/share/cat-cursor/libpreview.so.new
	mv $(HOME)/.local/share/cat-cursor/libpreview.so.new $(HOME)/.local/share/cat-cursor/libpreview.so
	install -d $(HOME)/.local/share/cat-cursor/Sounds
	install -m644 ../Sounds/*.wav $(HOME)/.local/share/cat-cursor/Sounds
	install -m644 meows/*.wav meows/CREDITS.md $(HOME)/.local/share/cat-cursor/Sounds/
	./studio-styles >$(HOME)/.local/share/cat-cursor/styles.ini
	$(HOME)/.local/bin/cat-cursor-studio --init

.PHONY: install-local-studio
