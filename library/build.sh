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
# One change in Espressif's own code, in a copy: with the crystal as its beat the sound does not need the fast clock, so the chip may be slow while it records
rm -rf components; mkdir components; cp -R "$IDF/components/esp_driver_i2s" components/
python3 - components/esp_driver_i2s/i2s_std.c <<'PATCH'
import sys
path = sys.argv[1]; text = open(path).read(); old = "esp_pm_lock_type_t pm_type = ESP_PM_APB_FREQ_MAX;"
parts = text.split(old); assert len(parts) == 3, "Espressif changed i2s_std.c"
new = old + "\n    if (%s->clk_src == I2S_CLK_SRC_XTAL) pm_type = ESP_PM_NO_LIGHT_SLEEP;"
open(path, "w").write(parts[0] + new % "(&std_cfg->clk_cfg)" + parts[1] + new % "clk_cfg" + parts[2])
PATCH
python3 "$here/settings.py" wish "$stock" sdkconfig.wish; cp sdkconfig.wish sdkconfig
[ -z "${MORE:-}" ] || printf "%s\n" $MORE >> sdkconfig                                # MORE="CONFIG_PM_PROFILING=y" counts how long it is how fast
export IDF_COMPONENT_MANAGER=0 IDF_TARGET=esp32s3; set +u; . "$IDF/export.sh" >/dev/null 2>&1; set -u
idf.py build > build.log 2>&1 || { grep -E "error|FAILED" build.log | head; echo "It did not build, see $work/build.log"; exit 1; }
python3 "$here/settings.py" join "$stock" build sdk
