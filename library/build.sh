#!/bin/bash
# Builds Espressif's libraries for the pendant with sleep between two moments (macOS). The ready-made ones cannot do that.
# Once before, about 6 GB:
#   git clone --depth 1 -b v6.1.1 --recurse-submodules --shallow-submodules https://github.com/espressif/esp-idf.git ~/esp/esp-idf
#   cd ~/esp/esp-idf && ./install.sh esp32s3 && python3 tools/idf_tools.py install cmake ninja
# Then ./build.sh (some minutes), and ../pendant/flash.sh uses them by itself. Arduino's own files are not changed.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); IDF=${IDF:-$HOME/esp/esp-idf}; work=${1:-$HOME/esp/cauta-libs}
stock=$HOME/Library/Arduino15/packages/esp32/tools/esp32s3-libs/4.0.0
[ -d "$stock" ] || { echo "The Arduino boards \"esp32\" 4.0.0 are not here"; exit 1; }
grep -q "$(git -C "$IDF" rev-parse --short=11 HEAD)" "$stock/versions.txt" || { echo "esp-idf is not the version that these boards were made with, see $stock/versions.txt"; exit 1; }
mkdir -p "$work/main"; cd "$work"; cp "$here/../pendant/partitions.csv" .
printf 'cmake_minimum_required(VERSION 3.22)\ninclude($ENV{IDF_PATH}/tools/cmake/project.cmake)\nproject(cauta_libs)\n' > CMakeLists.txt
echo 'idf_component_register(SRCS "main.c")' > main/CMakeLists.txt; echo 'void app_main(void) {}' > main/main.c
python3 "$here/settings.py" wish "$stock" sdkconfig.wish; cp sdkconfig.wish sdkconfig
export IDF_COMPONENT_MANAGER=0 IDF_TARGET=esp32s3; set +u; . "$IDF/export.sh" >/dev/null 2>&1; set -u
idf.py build > build.log 2>&1 || { grep -E "error|FAILED" build.log | head; echo "It did not build, see $work/build.log"; exit 1; }
python3 "$here/settings.py" join "$stock" build sdk
