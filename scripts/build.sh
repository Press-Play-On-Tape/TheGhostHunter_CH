#!/bin/sh
# Builds the sketch for CHGame without the Arduino IDE or arduino-cli: the
# board package's own compiler and recipe (platform.txt, boards.txt), with
# the IDE's default menu choices: Optimize "Smallest + LTO", "Newlib Nano",
# Peripherals "Game", USB "Serial".
#
#     sh scripts/build.sh [rev0|rev1|both]        (default both; from anywhere)
#
# Writes build/<board>/TheGhostHunter_CH.bin (and .elf, .map, .hex), the
# files scripts/make_chgame.py packs, and the SD menu's
# build/<board>/TheGhostHunter_CH.chg (the IDE's chgame-upload pack step).
set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
NAME=TheGhostHunter_CH
PKG=${CHGAME_PKG:-$HOME/Library/Arduino15/packages/CHGame}
P=$PKG/hardware/ch32v/0.4.1
BIN=$PKG/tools/riscv-none-embed-gcc/8.2.0/bin
PACK=$(ls -d "$PKG"/tools/chgame-upload/*/chgame-upload | tail -1)
[ -d "$P" ] || { echo "no CHGame board package at $P"; exit 1; }

build() {

  board=$1                                           # rev0 / rev1
  B=$(echo "$board" | sed 's/rev/Rev/')              # Rev0 / Rev1
  U=$(echo "$board" | tr a-z A-Z)                    # REV0 / REV1
  OUT=$ROOT/build/$board
  OBJ=$OUT/obj
  rm -rf "$OBJ"; mkdir -p "$OBJ/core" "$OBJ/CHGame" "$OBJ/CHGfx" "$OBJ/sketch"

  C=$P/cores/arduino
  SY=$P/system/CH32X035
  V=$P/variants/CH32X035/CHGame_$B

  EXTRA="-march=rv32imacxw -mabi=ilp32 -msmall-data-limit=8 -msave-restore -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common"
  CLOCK="-DSYSCLK_FREQ_48MHz_HSI=48000000 -DF_CPU=48000000"
  OPT="-Os -flto"
  PERIPH="-DUART_MODULE_ONLY -DTIM_MODULE_ONLY"
  INFO="-DARDUINO_ARCH_CH32 -DCH32X035 -DARDUINO=10607 -DCH32X035G8U -DVARIANT_H=\"variant_CHGame_$B.h\" -DUSE_CHGAME_USB_CDC -DARDUINO_CHGAME_$U"
  INC="-I$C/ch32/usb/ -I$C -I$C/avr/ -I$C/ch32/ -I$C/ch32/lib/ -I$SY/USER/ -I$SY/SRC/Core/ -I$SY/SRC/Debug/ -I$SY/SRC/Startup/ -I$SY/SRC/Peripheral/inc/ -I$SY/SRC/Peripheral/src/ -I$V"
  LIBINC="-I$P/libraries/CHGame/src -I$P/libraries/CHGfx/src"
  CFLAGS="$CLOCK $EXTRA -c $OPT -DNDEBUG -std=gnu99 $PERIPH $INFO"
  CXXFLAGS="$CLOCK $EXTRA -c $OPT -DNDEBUG -std=gnu++14 -fno-threadsafe-statics -fno-rtti -fno-exceptions -fno-use-cxa-atexit -fpermissive $PERIPH $INFO"
  SFLAGS="$EXTRA -x assembler-with-cpp $CLOCK -I$SY/SRC/Startup/ -I$C/ch32/ $INFO"

  # compile <source> <object> <extra includes>
  compile() {
    case "$1" in
      *.c)   "$BIN/riscv-none-embed-gcc" $CFLAGS $INC $3 -o "$2" "$1" ;;
      *.S)   "$BIN/riscv-none-embed-gcc" $SFLAGS $INC $3 -o "$2" -c "$1" ;;
      *)     "$BIN/riscv-none-embed-g++" $CXXFLAGS $INC $3 -o "$2" "$1" ;;
    esac
  }

  # The core (every source under cores/arduino) and the variant: core.a.
  n=0
  for f in $(find "$C" "$V" -name '*.c' -o -name '*.cpp' -o -name '*.S'); do
    n=$((n + 1)); compile "$f" "$OBJ/core/$n_$(basename "$f").o" ""
  done
  "$BIN/riscv-none-embed-gcc-ar" rcs "$OBJ/core.a" "$OBJ"/core/*.o

  # The libraries (dot_a_linkage: each an archive), from their src/.
  for lib in CHGame CHGfx; do
    for f in $(find "$P/libraries/$lib/src" -name '*.c' -o -name '*.cpp'); do
      compile "$f" "$OBJ/$lib/$(basename "$f").o" "$LIBINC"
    done
    "$BIN/riscv-none-embed-gcc-ar" rcs "$OBJ/$lib.a" "$OBJ/$lib"/*.o
  done

  # The sketch: the .ino (as the IDE makes it, with Arduino.h first) and src/.
  { echo '#include <Arduino.h>'; echo "#line 1 \"$ROOT/$NAME.ino\""; cat "$ROOT/$NAME.ino"; } > "$OBJ/sketch/$NAME.ino.cpp"
  objs="$OBJ/sketch/$NAME.ino.cpp.o"
  compile "$OBJ/sketch/$NAME.ino.cpp" "$objs" "$LIBINC -I$ROOT"
  for f in $(cd "$ROOT" && find src -name '*.cpp' -o -name '*.c'); do
    o="$OBJ/sketch/$(echo "$f" | tr / _).o"
    compile "$ROOT/$f" "$o" "$LIBINC -I$ROOT -I$ROOT/$(dirname "$f")"
    objs="$objs $o"
  done

  # Link (recipe.c.combine.pattern), then the .bin and .hex.
  "$BIN/riscv-none-embed-g++" $EXTRA -T "$SY/SRC/Ld/link_chgame_app.ld" -nostartfiles -Xlinker --gc-sections \
      "-Wl,-Map,$OUT/$NAME.map" -Wl,--defsym=__FLASH_SIZE=50944 -Wl,--defsym=__RAM_SIZE=18416 \
      --specs=nano.specs --specs=nosys.specs -flto-partition=one -Os -flto \
      -o "$OUT/$NAME.elf" "-L$OBJ" -Wl,--start-group $objs "$OBJ/CHGame.a" "$OBJ/CHGfx.a" -lprintf \
      -Wl,--whole-archive "$OBJ/core.a" -Wl,--no-whole-archive -lc -Wl,--end-group
  "$BIN/riscv-none-embed-objcopy" -O binary "$OUT/$NAME.elf" "$OUT/$NAME.bin"
  "$BIN/riscv-none-embed-objcopy" -O ihex "$OUT/$NAME.elf" "$OUT/$NAME.hex"
  "$PACK" pack -device "$board" "$OUT/$NAME.bin" > /dev/null

  # The IDE's size report.
  "$BIN/riscv-none-embed-size" -A "$OUT/$NAME.elf" | awk -v b="$board" -v f="$OUT/$NAME.bin" '
    /^\.(text|data|rodata) / { flash += $2 }
    /^\.(data|bss|noinit) /  { ram += $2 }
    END { printf "%s: flash %d of 50944 bytes (%d%%), RAM %d of 18416 bytes (%d%%)  -> %s\n", b, flash, flash * 100 / 50944, ram, ram * 100 / 18416, f }'

}

case "${1:-both}" in
  rev0|rev1) build "$1" ;;
  both)      build rev0; build rev1 ;;
  *)         echo "usage: sh scripts/build.sh [rev0|rev1|both]"; exit 1 ;;
esac
