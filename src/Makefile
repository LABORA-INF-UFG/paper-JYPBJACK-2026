.PHONY: native wasm clean

native: spectrum

spectrum: e3.o e3_connector.o e3_interface.o dapp.o spectrum.o net.o
	$(CXX) -O3 -o spectrum *.o ../asn1/*.o -pthread

wasm:
	$(CC)  -O3 -I../asn1 -c -pthread -fno-exceptions -o e3.o e3.c
	$(CXX) -O3 -I../asn1 -c -pthread -fno-exceptions -o e3_connector.o e3_connector.cpp
	$(CXX) -O3 -I../asn1 -c -pthread -fno-exceptions -o e3_interface.o e3_interface.cpp
	$(CXX) -O3 -I../eigen -c -pthread -fno-exceptions  -o dapp.o dapp.cpp
	$(CXX) -O3 -I../asn1 -c -pthread -fno-exceptions -o spectrum.o spectrum.cpp
	$(CXX) -O3 -Wl,--import-memory -Wl,--export-memory -Wl,--max-memory=268435456 -Wl,--allow-undefined -pthread -o spectrum.wasm  *.o ../asn1/*.o

clean:
	rm -f *.o spectrum *.wasm

%.o: %.c
	$(CC)  -O3 -I./eigen -I../asn1 -c -pthread -o $@ $<

%.o: %.cpp
	$(CXX) -O3 -I./eigen -I../asn1 -c -pthread -o $@ $<
