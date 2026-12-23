CC ?= cc
CFLAGS ?= -O2
WARNINGS = -std=c11 -Wall -Wextra -Werror -pedantic
VIDEO = src/video.c src/video.h

.PHONY: check
check: build/test_chiptune build/test_piezo_mix build/test_replay_stats build/test_video build/test_frame_pacing build/test_cheat_menu build/test_scan
	./build/test_chiptune
	./build/test_piezo_mix
	./build/test_replay_stats
	./build/test_cheat_menu
	./build/test_frame_pacing
	./build/test_video
	./build/test_scan

build/test_scan: tests/test_scan.c firmware/scan_worker.inc src/scan_window.h src/demo_video.h src/packed_row.h Makefile | build
	$(CC) $(CPPFLAGS) -Isrc -Ifirmware $(CFLAGS) $(WARNINGS) tests/test_scan.c $(LDFLAGS) -o $@

build/test_chiptune: tests/test_chiptune.c src/chiptune.c src/chiptune.h src/chip_mix.h Makefile | build
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(WARNINGS) tests/test_chiptune.c src/chiptune.c $(LDFLAGS) -o $@

build/test_video: tests/test_video.c src/demo_video.h src/demo_column_cache.h src/packed_row.h $(VIDEO) Makefile | build
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(WARNINGS) tests/test_video.c src/video.c $(LDFLAGS) -o $@

build:
	mkdir -p build

.PHONY: check-pad
check-pad: build/test_pad_keys
	./build/test_pad_keys

build/test_pad_keys: tests/test_pad_keys.cpp firmware/pad_keys.hpp firmware/qwst_pad.hpp build/rp2040-doom/src/doomkeys.h | build
	$(CXX) -std=c++17 -Wall -Wextra -Werror $(CXXFLAGS) -Ifirmware -Ibuild/rp2040-doom/src $< -o $@

build/test_frame_pacing: tests/test_frame_pacing.c src/frame_pacing.h Makefile | build
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(WARNINGS) $< $(LDFLAGS) -o $@

build/test_cheat_menu: tests/test_cheat_menu.c firmware/cheats.inc Makefile | build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $< $(LDFLAGS) -o $@

build/test_replay_stats: tests/test_replay_stats.c src/replay_stats.h Makefile | build
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(WARNINGS) $< $(LDFLAGS) -o $@

build/test_piezo_mix: tests/test_piezo_mix.c src/piezo_mix.h Makefile | build
	$(CC) $(CPPFLAGS) -Isrc $(CFLAGS) $(WARNINGS) $< $(LDFLAGS) -o $@
