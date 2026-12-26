# Third-party dependencies are vendored under third_party/ in the repository
# instead of being fetched at build time: the build must work offline (the
# Raspberry Pi runs at race venues) and stay reproducible. Update a dependency
# by re-vendoring the upstream source and committing it here.
CFLAGS= -Wall -Wextra -pedantic -g -O2 -fopenmp -std=c++14 -pthread -Ithird_party/cpp-httplib -Ithird_party/qrcodegen
CFLAGS += -DNDEBUG

SRC := src
BUILD := build

# Objects live in $(BUILD), which is gitignored; create it on demand so that
# a fresh clone can build without a manual mkdir.
$(BUILD):
	mkdir -p $(BUILD)
DOC := doc

CC:=g++

UNAME := $(shell uname -m)
ifeq ($(UNAME), armv7l)
ALLEGRO_FLAGS := $(shell pkg-config --cflags --libs allegro-5.0 allegro_main-5.0 allegro_primitives-5.0 allegro_ttf-5.0 allegro_font-5.0 allegro_audio-5.0 allegro_acodec-5.0 allegro_image-5.0)
CFLAGS += -DLEDSTRIPE
endif
ifeq ($(UNAME), x86_64)
ALLEGRO_FLAGS := $(shell pkg-config --cflags --libs allegro-5 allegro_main-5 allegro_primitives-5 allegro_ttf-5 allegro_font-5 allegro_audio-5 allegro_acodec-5 allegro_image-5)
endif

# boost_system is header-only since Boost 1.69; only link the compiled
# library when it is actually present (e.g. older Boost on the Pi).
BOOST_SYSTEM := $(shell ldconfig -p 2>/dev/null | grep -q libboost_system && echo -lboost_system)

CFILES:=serialize.cpp  server.cpp loghtml.cpp options.cpp query_performance_counter.cpp performance_counter.cpp data.cpp tournee_plan.cpp tournee_plan_creator.cpp tournee_plan_approximation_creator.cpp tournee_plan_brute_force_creator.cpp firework.cpp input.cpp
OFILES:=$(foreach f,$(CFILES),$(BUILD)/$(subst .cpp,.o,$f))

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

program: $(BUILD)/main.o $(OFILES) $(THIRDPARTY_OBJS)
	g++ $(OFILES) $(THIRDPARTY_OBJS) $(BUILD)/main.o $(CFLAGS) $(allegro-config --libs) -lallegro $(ALLEGRO_FLAGS) -lboost_thread $(BOOST_SYSTEM) -lglut -lGL -o program

programpi: $(BUILD)/mainpi.o $(OFILES) $(THIRDPARTY_OBJS)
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
