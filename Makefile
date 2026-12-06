CC ?= cc
ZIG ?= zig
PYTHON ?= python3
NODE ?= node
CFLAGS ?= -O2 -Wall -Wextra -Werror
COMMON = src/game.c src/vm.c
HEADERS = src/game.h src/vm.h build/generated/rules.h
CPPFLAGS += -Isrc -Ibuild/generated

.PHONY: all linux windows web test test32 clean
all: linux windows web
linux: build/linux/impulse84
windows: build/windows/Impulse84.exe
web: build/web/Impulse84.html

build/generated/rules.h: rules/game.vm tools/assemble.py
	@mkdir -p $(@D)
	$(PYTHON) tools/assemble.py $< $@

build/linux/impulse84: src/terminal.c $(COMMON) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) -std=c11 $(CFLAGS) $(CPPFLAGS) src/terminal.c $(COMMON) -o $@

build/windows/Impulse84.exe: src/terminal.c $(COMMON) $(HEADERS)
	@mkdir -p $(@D)
	$(ZIG) cc -target x86-windows-gnu -std=c11 $(CFLAGS) $(CPPFLAGS) src/terminal.c $(COMMON) -o $@

build/web/game.wasm: src/web.c $(COMMON) $(HEADERS)
	@mkdir -p $(@D)
	$(ZIG) cc -target wasm32-freestanding -Oz -nostdlib -Wl,--no-entry -Wl,--export=web_init -Wl,--export=web_step -Wl,--export=web_state $(CPPFLAGS) src/web.c $(COMMON) -o $@

build/web/Impulse84.html: build/web/game.wasm web/index.html tools/embed.py
	$(PYTHON) tools/embed.py web/index.html $< $@

build/tests/native: tests/spec.c $(COMMON) $(HEADERS)
	@mkdir -p $(@D)
	$(CC) -std=c11 $(CFLAGS) $(CPPFLAGS) tests/spec.c $(COMMON) -o $@

build/tests/spec.wasm: tests/spec.c $(COMMON) $(HEADERS)
	@mkdir -p $(@D)
	$(ZIG) cc -target wasm32-freestanding -DTEST_WASM -Oz -nostdlib -Wl,--no-entry -Wl,--export=run_tests $(CPPFLAGS) tests/spec.c $(COMMON) -o $@

test: build/tests/native
	./build/tests/native

test32: build/tests/spec.wasm
	$(NODE) tests/wasm.mjs

clean:
	rm -rf build
