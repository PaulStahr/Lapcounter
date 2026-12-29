# Third-party dependencies are vendored under third_party/ in the repository
# instead of being fetched at build time: the build must work offline (the
# Raspberry Pi runs at race venues) and stay reproducible. Update a dependency
# by re-vendoring the upstream source and committing it here.
CFLAGS= -Wall -Wextra -pedantic -g -O2 -fopenmp -std=c++14 -pthread -Ithird_party/cpp-httplib -Ithird_party/qrcodegen
CFLAGS += -DNDEBUG
# -Wno-psabi: ARM GCC >= 7.1 (e.g. 8 on Raspberry Pi OS) prints "parameter
# passing ... changed in GCC 7.1" notes for struct-by-value calls; the whole
# program is built with a single toolchain, so there is no ABI mixing to worry about.
CFLAGS += -Wno-psabi

SRC := src
BUILD := build

# Objects live in $(BUILD), which is gitignored; create it on demand so that
# a fresh clone can build without a manual mkdir.
$(BUILD):
	mkdir -p $(BUILD)
DOC := doc

CC:=g++

# Allegro 5.0 and 5.2.x ship identical pkg-config names (allegro-5,
# allegro_main-5, ...), so one definition works on all build machines.
ALLEGRO_FLAGS := $(shell pkg-config --cflags --libs allegro-5 allegro_main-5 allegro_primitives-5 allegro_ttf-5 allegro_font-5 allegro_audio-5 allegro_acodec-5 allegro_image-5)

UNAME := $(shell uname -m)
ifeq ($(UNAME), armv7l)
CFLAGS += -DLEDSTRIPE
endif

# boost_system is header-only since Boost 1.69; only link the compiled
# library when it is actually present (e.g. older Boost on the Pi).
BOOST_SYSTEM := $(shell ldconfig -p 2>/dev/null | grep -q libboost_system && echo -lboost_system)

CFILES:=serialize.cpp server.cpp loghtml.cpp options.cpp query_performance_counter.cpp performance_counter.cpp data.cpp tournee_plan.cpp tournee_plan_creator.cpp tournee_plan_approximation_creator.cpp tournee_plan_brute_force_creator.cpp firework.cpp input.cpp themes.cpp
OFILES:=$(foreach f,$(CFILES),$(BUILD)/$(subst .cpp,.o,$f))

# Theme artwork: SVG sources live in "AI Export/" and are rendered to PNG under
# are rendered to PNG under $(BUILD)/themes/ at build time so the Allegro
# app can load them without committing generated images. The source directory
# name contains a space, which GNU make cannot express in a target or
# prerequisite, so a space-free symlink into $(BUILD) is used to reference the
# sources. One PNG target per SVG is generated below, so make tracks each
# file individually and only re-renders what actually changed.
SVG_SRC := AI Export
SVG_LINK := $(BUILD)/svg-src

$(SVG_LINK): | $(BUILD)
	@rm -rf $@ && ln -s "../$(SVG_SRC)" $@

# Space-free list of the SVG sources, relative to the symlink; empty when the
# artwork directory is absent (e.g. fresh clone without it).
SVG_FILES := $(shell cd "$(SVG_SRC)" 2>/dev/null && find . -name '*.svg' | sort)
SVG_PNGS := $(patsubst ./%.svg,$(BUILD)/themes/%.png,$(SVG_FILES))

# Inkscape 1.0 changed the export CLI: 0.9x releases (e.g. the stock package
# on Raspberry Pi OS) take --export-png=<file>, 1.x takes
# --export-type=png --export-filename=<file>. Pick the syntax matching the
# installed version so the same Makefile works on both.
INKSCAPE_VER := $(shell inkscape --version 2>/dev/null | awk '{print $$2}')
ifeq ($(filter 1%,$(INKSCAPE_VER)),)
INKSCAPE_EXPORT := --export-png
else
INKSCAPE_EXPORT := --export-type=png --export-filename
endif

define svg_png_rule
$(BUILD)/themes/$$(patsubst ./%.svg,%.png,$(1)): $(SVG_LINK) $(SVG_LINK)/$(1:./%=%)
	@mkdir -p $$(dir $$@)
	@inkscape $(INKSCAPE_EXPORT) "$$@" --export-dpi=96 "$(SVG_LINK)/$(1:./%=%)" >/dev/null
sprites: $(BUILD)/themes/$$(patsubst ./%.svg,%.png,$(1))
endef
$(foreach f,$(SVG_FILES),$(eval $(call svg_png_rule,$(f))))

# Fonts used by the themes are copied verbatim into the build tree. Listed via
# shell (not wildcard) because the source directory name contains a space.
SVG_FONT_SRCS := $(shell cd "$(SVG_SRC)" 2>/dev/null && find . \( -name '*.ttf' -o -name '*.otf' \) | sort)
THEME_ASSETS := $(SVG_PNGS) $(if $(SVG_FONT_SRCS),$(BUILD)/themes/fonts)

ifneq ($(SVG_FONT_SRCS),)
$(BUILD)/themes/fonts: $(SVG_LINK) $(addprefix $(SVG_LINK)/,$(SVG_FONT_SRCS)) | $(BUILD)
	@mkdir -p $@
	@cp $(addprefix $(SVG_LINK)/,$(SVG_FONT_SRCS)) $@/
endif

define built_object
$(BUILD)/$(subst .cpp,.o,$f): $(SRC)/$f $(SRC)/$(subst .cpp,.h,$f) | $(BUILD)
	$(CC) -c $(CFLAGS) $(DFLAGS) $(LDFLAGS) $(SRC)/$f -o $(BUILD)/$(subst .cpp,.o,$f)
endef
$(foreach f,$(CFILES),$(eval $(call built_object)))

# Vendored third-party source: Nayuki QR-Code-generator (MIT), used for the
# scannable web-UI QR code in the menu.
THIRDPARTY_OBJS := $(BUILD)/qrcodegen.o

$(BUILD)/qrcodegen.o: third_party/qrcodegen/qrcodegen.cpp third_party/qrcodegen/qrcodegen.hpp | $(BUILD)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD)/main.o: $(SRC)/main.cpp | $(BUILD)
	g++ -c $(SRC)/main.cpp -g $(CFLAGS) $(allegro-config --libs) -o $(BUILD)/main.o

$(BUILD)/mainpi.o: $(SRC)/main.cpp | $(BUILD)
	g++ -c $(SRC)/main.cpp -g $(CFLAGS) $(allegro-config --libs) -DRASPBERRY_PI -o $(BUILD)/mainpi.o

$(DOC)/documentation.pdf: $(DOC)/documentation.tex
	pdflatex -output-directory $(DOC)/ $(DOC)/documentation.tex

program: $(BUILD)/main.o $(OFILES) $(THIRDPARTY_OBJS) $(THEME_ASSETS)
	g++ $(OFILES) $(THIRDPARTY_OBJS) $(BUILD)/main.o $(CFLAGS) $(allegro-config --libs) -lallegro $(ALLEGRO_FLAGS) -lboost_thread $(BOOST_SYSTEM) -lglut -lGL -o program

programpi: $(BUILD)/mainpi.o $(OFILES) $(THIRDPARTY_OBJS) $(THEME_ASSETS)
	g++ $(OFILES) $(THIRDPARTY_OBJS) $(BUILD)/mainpi.o -g $(CFLAGS) $(allegro-config --libs) -DRASPBERRY_PI -lwiringPi -lallegro $(ALLEGRO_FLAGS) -lboost_thread $(BOOST_SYSTEM) -lglut -lGL -o programpi libws2811.a

define build_plan
plans/plan_$i_$j.html: program
	-./program --print_plan $i 4 $j 2 plans/plan_$i_$j.html
endef
$(foreach i, 8 9 10 11 12, $(foreach j, 8 9 10 11 12 13 14 15 16 17 18 19 20 21 22 23 24, $(eval $(call build_plan))))

#program: main.cpp dat.o loghtml.o server.o query_performance_counter.o tournee_plan_creator.o performance_counter.o tournee_plan_brute_force_creator.o tournee_plan_approximation_creator.o
#	g++ main.cpp dat.o loghtml.o server.o query_performance_counter.o tournee_plan_creator.o performance_counter.o tournee_plan_brute_force_creator.o tournee_plan_approximation_creator.o -g $(CFLAGS) $(allegro-config --libs) -lallegro $(ALLEGRO_FLAGS) -lboost_thread -lboost_system -o program

#programpi: main.cpp dat.o loghtml.o server.o query_performance_counter.o tournee_plan_creator.o performance_counter.o tournee_plan_brute_force_creator.o tournee_plan_approximation_creator.o
#	g++ main.cpp dat.o loghtml.o server.o query_performance_counter.o tournee_plan_creator.o performance_counter.o tournee_plan_brute_force_creator.o tournee_plan_approximation_creator.o -g $(CFLAGS) $(allegro-config --libs) -DRASPBERRY_PI -lwiringPi -lallegro $(ALLEGRO_PIFLAGS) -lboost_thread -lboost_system -o programpi

screenshots: program
	./scripts/screenshot_test.sh

race-screenshots: program
	./scripts/race_screenshot_test.sh

test: program
	./scripts/sound_test.sh
	./scripts/screenshot_test.sh
	./scripts/race_screenshot_test.sh
	@if python3 -c 'from Xlib import display' 2>/dev/null; then ./scripts/click_test.sh; else echo "SKIP: click_test.sh (python3-xlib missing)"; fi

clean:
	rm -f $(BUILD)/*.o
	rm -f program
	rm -f programpi
	rm -rf $(BUILD)/themes
	rm -f $(SVG_LINK)
