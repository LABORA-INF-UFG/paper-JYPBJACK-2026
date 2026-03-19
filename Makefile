ASN1C=$(ASN1C_PATH)/bin/asn1c

ASN1_FILE=defs/e3.asn
ASN1_OUTPUT_DIR=asn1

CC=gcc
CXX=g++

WASM_CC=$(WASI_SDK_PATH)/bin/clang --sysroot=${WASI_SDK_PATH}/share/wasi-sysroot --target=wasm32-wasip1-threads
WASM_CXX=$(WASI_SDK_PATH)/bin/clang++ --sysroot=${WASI_SDK_PATH}/share/wasi-sysroot --target=wasm32-wasip1-threads

.PHONY: all native wasm clean

all:
	@echo "Please specify a target to build: native or wasm"

native:
	echo "Compiling ASN.1 file with asn1c..."
	mkdir -p $(ASN1_OUTPUT_DIR)

	$(ASN1C) -pdu=auto -fno-include-deps -fcompound-names -findirect-choice -gen-PER -gen-OER -no-gen-example -D $(ASN1_OUTPUT_DIR) $(ASN1_FILE)

	# This is necessary to build correctly the OER
	cp $(ASN1C_PATH)/share/asn1c/BIT_STRING_oer.c $(ASN1_OUTPUT_DIR)

	echo "Compiling native..."

	cd $(ASN1_OUTPUT_DIR) && $(MAKE) CC=$(CC) CXX=$(CXX)
	cd src && $(MAKE) native CC=$(CC) CXX=$(CXX)

wasm:
	echo "Compiling ASN.1 file with asn1c..."
	mkdir -p $(ASN1_OUTPUT_DIR)

	$(ASN1C) -pdu=auto -fno-include-deps -fcompound-names -findirect-choice -gen-PER -gen-OER -no-gen-example -D $(ASN1_OUTPUT_DIR) $(ASN1_FILE)

	# This is necessary to build correctly the OER
	cp $(ASN1C_PATH)/share/asn1c/BIT_STRING_oer.c $(ASN1_OUTPUT_DIR)

	echo "Compiling wasm..."

	cd $(ASN1_OUTPUT_DIR) && $(MAKE) CC="$(WASM_CC)" CXX="$(WASM_CXX)"
	cd src && $(MAKE) wasm CC="$(WASM_CC)" CXX="$(WASM_CXX)"

clean:
	cd $(ASN1_OUTPUT_DIR) && $(MAKE) clean
	cd src && $(MAKE) clean
