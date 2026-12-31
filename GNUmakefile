
CC = gcc
CXX = g++

CONFIG ?= debug
CXXFLAGS = -Iinclude
LDFLAGS = -Llib -lSDL3 -lSDL3_ttf -lSDL3_image
ifeq ($(CONFIG),release)
	CXXFLAGS += -O2 -DNDEBUG
	LDFLAGS += -mwindows
else
	CXXFLAGS += -g -O0 -D_DEBUG
	LDFLAGS += -mconsole
endif
 

objs = obj/$(CONFIG)/main.o 

.PHONY: all debug release

all: build/$(CONFIG)/main.exe

debug:
	@$(MAKE) CONFIG=debug

release:
	@$(MAKE) CONFIG=release

compiledb:
	$(MAKE) -Bnwk | python -m compiledb -p - --parse build.log


obj/$(CONFIG)/%.o:source/%.c
	@echo CC $<
	$(CC) $< -c -o $@

obj/$(CONFIG)/%.o:source/%.cpp
	@echo CXX $<
	$(CC) $< -c -o $@ $(CXXFLAGS)

build/$(CONFIG)/main.exe: $(objs)
	@echo LD $@
	$(CXX) $^ -o $@ $(LDFLAGS)

