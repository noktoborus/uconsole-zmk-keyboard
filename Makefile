UCONSOLE_WEST_DIR ?= $(CURDIR)/build/west
WEST := $(abspath $(UCONSOLE_WEST_DIR))
export ZEPHYR_BASE := $(WEST)/zephyr

ARM_GCC = $(shell command -v arm-none-eabi-gcc)
export ZEPHYR_TOOLCHAIN_VARIANT ?= gnuarmemb
ifeq ($(ZEPHYR_TOOLCHAIN_VARIANT),gnuarmemb)
export GNUARMEMB_TOOLCHAIN_PATH ?= $(patsubst %/bin/arm-none-eabi-gcc,%,$(ARM_GCC))
else ifeq ($(ZEPHYR_TOOLCHAIN_VARIANT),cross-compile)
export CROSS_COMPILE ?= $(patsubst %gcc,%,$(ARM_GCC))
endif

.PHONY: build update

build: update
	cd "$(WEST)" && west build -d build -p always -b uconsole_keyboard zmk/app -- \
		-DZephyr_DIR="$(ZEPHYR_BASE)/share/zephyr-package/cmake" \
		-DZMK_CONFIG="$(CURDIR)/config" -DZMK_EXTRA_MODULES="$(CURDIR)" $(CMAKE_ARGS)
	mkdir -p build/zephyr
	install -m 0644 "$(WEST)/build/zephyr/zmk.bin" "$(WEST)/build/zephyr/zmk.map" build/zephyr/
	if [ "$$(id -u)" = 0 ]; then \
		chown --reference=. build build/zephyr build/zephyr/zmk.bin build/zephyr/zmk.map; \
	fi

update:
	mkdir -p "$(WEST)/manifest"
	cp west.yml "$(WEST)/manifest/"
	cd "$(WEST)" && if [ ! -f .west/config ]; then west init -l manifest; fi
	cd "$(WEST)" && west update --narrow --fetch-opt=--depth=1
