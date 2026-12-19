# Host tests of the port's pure functions: native gcc, ASan + UBSan, no retail image (src/retail_data.h host form).
#   make -C tests/host run
CC      ?= gcc
CFLAGS  := -std=gnu11 -O1 -g -Wall -Wextra -Wno-unused-parameter -fsanitize=address,undefined -fno-sanitize-recover=all -I../../src
SRC     := ../../src
PORT    := $(SRC)/crt.c $(SRC)/rng.c $(SRC)/scene.c $(SRC)/audio.c $(SRC)/pacer.c $(SRC)/app.c $(SRC)/gate.c $(SRC)/fade.c $(SRC)/field.c $(SRC)/font.c $(SRC)/title.c $(SRC)/event.c $(SRC)/ending.c $(SRC)/assets.c $(SRC)/save.c $(SRC)/movie.c $(SRC)/boss.c $(SRC)/actor.c $(SRC)/actorrun.c $(SRC)/ai.c $(SRC)/shots.c $(SRC)/effects.c $(SRC)/ground.c $(SRC)/menu.c $(SRC)/archive.c $(SRC)/worldmap.c $(SRC)/sysapi.c
B       := ../../build/host-tests
TESTS   := $(patsubst %.c,$(B)/%,$(wildcard test_*.c))

.PHONY: all run clean
all: $(TESTS)
$(B)/test_%: test_%.c $(PORT) check.h
	@mkdir -p $(B)
	$(CC) $(CFLAGS) -o $@ $< $(PORT) -lm
run: all
	@set -e; for t in $(TESTS); do $$t; done; echo "host tests: all passed"
clean:
	rm -rf $(B)
