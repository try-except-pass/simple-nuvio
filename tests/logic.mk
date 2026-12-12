# The app is compiled once into an archive; each area links one program from it.
OUT := build/test/$(shell uname -s | cut -d- -f1)
CC ?= gcc
ALL := $(patsubst tests/logic/test_%.c,%,$(wildcard tests/logic/test_*.c))
PICK := $(or $(AREAS),$(ALL) secrets)
CFLAGS := -std=gnu17 -Isrc -Itests/logic -O1 -g $(shell pkg-config --cflags sdl2 SDL2_image SDL2_ttf)
LIBS := $(shell pkg-config --libs sdl2 SDL2_image SDL2_ttf zlib) -pthread -lm
ifneq ($(findstring _NT,$(shell uname -s)),)
CFLAGS += -DNV_WINDOWS -D_POSIX_THREAD_SAFE_FUNCTIONS -D_FILE_OFFSET_BITS=64 -D_CRT_RAND_S \
  -isystem src/win/posix -include src/win/compat.h
LIBS += $(shell pkg-config --libs mpv) -lGLESv2 -lEGL -lws2_32 -ladvapi32 -Wl,--stack,8388608
SRC := $(wildcard src/*.c src/dts/*.c src/win/*.c)
else
CFLAGS += -DNV_LINUX_DESKTOP $(shell pkg-config --cflags glesv2 egl)
LIBS += $(shell pkg-config --libs glesv2 egl) -ldl
SRC := $(wildcard src/*.c src/dts/*.c)
endif
OBJ := $(patsubst %.c,$(OUT)/obj/%.o,$(SRC))

.PHONY: all
all: $(addprefix run-,$(PICK))

# No server keys: nothing in a logic test talks to a server.
$(OUT)/obj/%.o: %.c tests/logic.mk
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -w -MMD -MP -c $< -o $@
-include $(OBJ:.o=.d)

$(OUT)/libapp.a: $(OBJ)
	@rm -f $@
	@ar rcs $@ $(OBJ)

$(OUT)/test_%: tests/logic/test_%.c $(wildcard tests/logic/*.h) src/select.h $(OUT)/libapp.a
	@$(CC) $(CFLAGS) $< $(OUT)/libapp.a $(LIBS) -o $@

run-%: $(OUT)/test_%
	@$<

run-secrets:
	@bash tests/secrets.sh

.PRECIOUS: $(OUT)/test_%
