CXX ?= g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra

FUENTES := $(filter-out src/main.cpp,$(wildcard src/*.cpp)) $(wildcard src/modulos/*.cpp)
CABECERAS := $(wildcard src/*.hpp src/modulos/*.hpp tests/*.hpp)
PRUEBAS := $(wildcard tests/*.cpp)

urban_os: src/main.cpp $(FUENTES) $(CABECERAS)
	$(CXX) $(CXXFLAGS) -Isrc -o $@ $(filter %.cpp,$^)

correr_pruebas: $(PRUEBAS) $(FUENTES) $(CABECERAS)
	$(CXX) $(CXXFLAGS) -Isrc -o $@ $(filter %.cpp,$^)

pruebas: correr_pruebas
	./correr_pruebas

generar_stress: herramientas/generar_stress.cpp
	$(CXX) $(CXXFLAGS) -o $@ $<

limpiar:
	rm -f urban_os correr_pruebas generar_stress *.exe

.PHONY: pruebas limpiar
