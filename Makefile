.PHONY: all clean overlay dist docker-build release-zip

all: overlay dist

overlay:
	$(MAKE) -C overlay

dist: overlay
	mkdir -p dist/switch/.overlays
	cp overlay/quickdeck.ovl dist/switch/.overlays/quickdeck.ovl
	@echo "Done: copy dist/ to SD root"

release-zip: dist
	rm -f QuickDeck-sdout.zip
	cd dist && zip -r ../QuickDeck-sdout.zip .
	@echo "Wrote QuickDeck-sdout.zip"

clean:
	$(MAKE) -C overlay clean
	rm -rf dist QuickDeck-sdout.zip

docker-build:
	docker run --rm -v "$(CURDIR):/src" -w /src devkitpro/devkita64:latest bash -lc "git config --global --add safe.directory /src && make clean && make all && make release-zip"
