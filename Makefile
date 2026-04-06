BUILD_DIR  := build
TESTS_DIR  := tests

COMPUTERCARD_URL := https://raw.githubusercontent.com/TomWhitwell/Workshop_Computer/main/Demonstrations%2BHelloWorlds/PicoSDK/ComputerCard/ComputerCard.h
PICO_SDK_IMPORT_URL := https://raw.githubusercontent.com/TomWhitwell/Workshop_Computer/main/Demonstrations%2BHelloWorlds/PicoSDK/ComputerCard/pico_sdk_import.cmake

.PHONY: all deps build test clean

all: build

## Download ComputerCard.h and pico_sdk_import.cmake from the Workshop Computer repo
deps: ComputerCard.h pico_sdk_import.cmake

ComputerCard.h:
	curl -fsSL $(COMPUTERCARD_URL) -o $@

pico_sdk_import.cmake:
	curl -fsSL $(PICO_SDK_IMPORT_URL) -o $@

## Configure and compile the Pico firmware
build: deps
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Release
	cmake --build $(BUILD_DIR) --parallel

## Build and run the host-side unit tests
test:
	$(MAKE) -C $(TESTS_DIR) test

## Remove all build artefacts (does not remove downloaded deps)
clean:
	rm -rf $(BUILD_DIR)
	$(MAKE) -C $(TESTS_DIR) clean

## Remove build artefacts AND downloaded dep files
distclean: clean
	rm -f ComputerCard.h pico_sdk_import.cmake
