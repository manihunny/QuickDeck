.PHONY: all clean overlay sysmodule dist docker-build release-zip

QD_TID := 00FF000071646BFF

all: sysmodule overlay dist

sysmodule:
	$(MAKE) -C sysmodule

overlay:
	$(MAKE) -C overlay

dist: sysmodule overlay
	mkdir -p dist/atmosphere/contents/$(QD_TID)/flags
	mkdir -p dist/switch/.overlays
	cp sysmodule/quickdeck.nsp dist/atmosphere/contents/$(QD_TID)/exefs.nsp
	touch dist/atmosphere/contents/$(QD_TID)/flags/boot2.flag
	printf '%s\n' '{' '  "name": "QuickDeck",' '  "tid": "$(QD_TID)",' '  "requires_reboot": true' '}' > dist/atmosphere/contents/$(QD_TID)/toolbox.json
	cp overlay/quickdeck.ovl dist/switch/.overlays/quickdeck.ovl
	@echo "Done: copy dist/ to SD root (reboot once for sysmodule)"

release-zip: dist
	rm -f QuickDeck-sdout.zip
	cd dist && zip -r ../QuickDeck-sdout.zip .
	@echo "Wrote QuickDeck-sdout.zip"

clean:
	$(MAKE) -C sysmodule clean
	$(MAKE) -C overlay clean
	rm -rf dist QuickDeck-sdout.zip

docker-build:
	docker run --rm -v "$(CURDIR):/src" -w /src devkitpro/devkita64:latest bash -lc "git config --global --add safe.directory /src && make clean && make all && make release-zip"
