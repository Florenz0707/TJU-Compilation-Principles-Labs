# Modular build for lexer

SHELL := /usr/bin/bash
.SHELLFLAGS := -o pipefail -c

CC := gcc
CXXSTD := -std=gnu++17
CXXFLAGS := -O2 -pipe -Wall -Wextra -Wno-unused-parameter -Wno-sign-compare -Iinclude
LDFLAGS := -lstdc++

SRC := \
  src/main.cpp \
  src/regex.cpp \
  src/dfa.cpp \
  src/tokens.cpp \
  src/lexer.cpp

BIN := lexer
TEST_DIR := test
OUT_DIR := $(TEST_DIR)/out

.PHONY: all clean run test test-verbose ensure-outdir

all: $(BIN)

$(BIN): $(SRC)
	$(CC) $(CXXSTD) $(CXXFLAGS) -o $@ $^ $(LDFLAGS)

run: $(BIN)
	@echo "Run: provide input via stdin (Ctrl-D to end)." ; ./$(BIN) | cat

ensure-outdir:
	@mkdir -p $(OUT_DIR)

# test: generate outputs and write diffs (UTF-8) using bash tooling
# single line to avoid CRLF issues on some makes

test: $(BIN) ensure-outdir
	@mkdir -p $(OUT_DIR); for f in $(TEST_DIR)/*.sy; do [ -e "$$f" ] || continue; in="$$f"; base=$${in%.sy}; name=$${base##*/}; ref="$$base.ref"; out="$(OUT_DIR)/$$name.out"; diffp="$(OUT_DIR)/$$name.diff"; ./$(BIN) < "$$in" > "$$out"; if [ -f "$$ref" ]; then if command -v diff >/dev/null 2>&1; then diff -u "$$ref" "$$out" > "$$diffp" || true; else fc /n "$$ref" "$$out" > "$$diffp" || true; fi; echo "[DONE] $$name (diff -> $$diffp)"; else echo "[GEN ] $$name -> $$out (no .ref to compare)"; : > "$$diffp"; fi; done

# verbose

test-verbose: $(BIN) ensure-outdir
	@mkdir -p $(OUT_DIR); for f in $(TEST_DIR)/*.sy; do [ -e "$$f" ] || continue; in="$$f"; base=$${in%.sy}; name=$${base##*/}; ref="$$base.ref"; out="$(OUT_DIR)/$$name.out"; diffp="$(OUT_DIR)/$$name.diff"; ./$(BIN) < "$$in" | tee "$$out" > /dev/null; if [ -f "$$ref" ]; then if command -v diff >/dev/null 2>&1; then diff -u "$$ref" "$$out" > "$$diffp" || true; else fc /n "$$ref" "$$out" > "$$diffp" || true; fi; echo "[DONE] $$name (diff -> $$diffp)"; else echo "[GEN ] $$name -> $$out (no .ref to compare)"; : > "$$diffp"; fi; done

clean:
	@rm -f $(BIN) $(BIN).exe
	@rm -rf $(OUT_DIR)
