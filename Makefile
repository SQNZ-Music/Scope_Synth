# make plugin-mac   Mac: Intel und Apple Silicon in einem, Ergebnis in bin/
# make plugin       dieser Rechner
# make installieren Mac: Plugin fuer den eigenen Benutzer einrichten
# make test         Klangkern pruefen
B = build
A = $(B)/ScopeSynth_artefacts/Release
N = Scope Synth
JOBS ?= $(shell getconf _NPROCESSORS_ONLN)
# Fehlt CMake, wird es nur in diesen Ordner geladen (python3 kommt mit Apples Kommandozeilen-Werkzeugen)
CMAKE ?= $(shell command -v cmake || echo .venv/bin/cmake)

plugin: $(CMAKE)
	"$(CMAKE)" -S . -B $(B) -G "Unix Makefiles" -DCMAKE_BUILD_TYPE=Release $(FLAGS)
	"$(CMAKE)" --build $(B) -j$(JOBS)
	rm -rf bin && mkdir -p bin
	cp -R "$(A)/VST3/$(N).vst3" bin/
	if [ -d "$(A)/AU" ]; then cp -R "$(A)/AU/$(N).component" "$(A)/Standalone/$(N).app" bin/; for i in bin/*; do codesign --force --deep -s - "$$i"; done; fi

plugin-mac: FLAGS = "-DCMAKE_OSX_ARCHITECTURES=x86_64;arm64" -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
plugin-mac: plugin

installieren:
	mkdir -p ~/Library/Audio/Plug-Ins/VST3 ~/Library/Audio/Plug-Ins/Components
	rm -rf ~/Library/Audio/Plug-Ins/VST3/"$(N).vst3" ~/Library/Audio/Plug-Ins/Components/"$(N).component"
	cp -R "bin/$(N).vst3" ~/Library/Audio/Plug-Ins/VST3/
	cp -R "bin/$(N).component" ~/Library/Audio/Plug-Ins/Components/

test:
	mkdir -p $(B)
	$(CXX) -std=c++17 -O3 -o $(B)/klang_test Tests/klang_test.cpp
	$(B)/klang_test

.venv/bin/cmake:
	python3 -m venv .venv
	.venv/bin/pip install --quiet "cmake<4"

clean:
	rm -rf $(B) bin

.PHONY: plugin plugin-mac installieren test clean
