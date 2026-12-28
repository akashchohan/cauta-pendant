#!/usr/bin/env python3
"""The settings of Espressif's libraries for the pendant: those of the Arduino boards "esp32" 4.0.0 for our kind of memory, and naps.

    settings.py wish STOCK FILE          writes the sdkconfig that build.sh builds with
    settings.py join STOCK BUILD SDK     makes SDK from the ready-made libraries, with the new ones in their place"""
import pathlib, re, shutil, subprocess, sys
YES = ['PM_ENABLE', 'FREERTOS_USE_TICKLESS_IDLE',                                                             # it sleeps when nobody has anything to do
       'BT_CTRL_MODEM_SLEEP', 'BT_CTRL_MODEM_SLEEP_MODE_1',                                                  # the radio rests between two meetings with the phone
       'BT_CTRL_LPCLK_SEL_MAIN_XTAL', 'BT_CTRL_MAIN_XTAL_PU_DURING_LIGHT_SLEEP',                             # the board has no second crystal that keeps the time for the radio
       'SPI_MASTER_ISR_IN_IRAM',                                                                             # a picture goes out in many pieces: between two of them nobody waits for the flash
       'PM_LIGHT_SLEEP_CALLBACKS', 'PM_LIGHTSLEEP_TICK_OVERFLOW_PROTECTION']                                 # nap.h counts them; one that lasts a little too long is no error
NO = ['PM_POWER_DOWN_CPU_IN_LIGHT_SLEEP', 'PM_CPU_RETENTION_DYNAMIC', 'PM_SLP_IRAM_OPT', 'PM_ESP_SLEEP_POWER_DOWN_CPU',      # they save little and cost much of the quick memory
      'PM_RESTORE_CACHE_TAGMEM_AFTER_LIGHT_SLEEP', 'PM_POWER_DOWN_TAGMEM_IN_LIGHT_SLEEP', 'ESP_SYSTEM_PM_POWER_DOWN_CPU', 'BT_CTRL_SLEEP_MODE_EFF', 'BT_CTRL_SLEEP_CLOCK_EFF', 'SPIRAM_MEMTEST']
KIND = 'dio_opi'
def header(path): return {m[1]: m[2] for m in (re.match(r'#define CONFIG_(\w+) (.*)', l) for l in open(path)) if m}
def config(path): return {m[1]: m[2] for m in (re.match(r'CONFIG_(\w+)=(.*)', l) for l in open(path)) if m}

def wish(stock, to):
    ours, all_ = header(stock / KIND / 'include/sdkconfig.h'), config(stock / 'sdkconfig')
    c = {k: v for k, v in all_.items() if k in ours or v == '""'}
    for k, v in ours.items():
        if v.startswith('CONFIG_') or k.startswith('ARDUINO_IDF_') or k == 'IDF_INIT_VERSION': c.pop(k, None) if not v.startswith('CONFIG_') else None; continue
        if k not in c: c[k] = 'y' if v == '1' else v
        elif c[k] != 'y' and not c[k].startswith('0x'): c[k] = v
    for k in NO: c.pop(k, None)
    c.update({k: 'y' for k in YES}); c['FREERTOS_IDLE_TIME_BEFORE_SLEEP'] = '3'
    off = {l.split()[1][7:] for l in open(stock / 'sdkconfig') if l.endswith('is not set\n')} | set(NO)
    pathlib.Path(to).write_text(''.join(f'CONFIG_{k}={v}\n' for k, v in c.items()) + ''.join(f'# CONFIG_{k} is not set\n' for k in sorted(off - set(c)) if not k.endswith('_EFF')))

def join(stock, build, sdk):
    if sdk.exists(): shutil.rmtree(sdk)
    subprocess.run(['cp', '-cR', stock, sdk], check=True); new = 0      # a copy that takes no room until something in it changes
    for lib in build.glob('esp-idf/**/*.a'):
        if 'mbedtls' in lib.parts: continue                               # several of the same name lie there, and sleep changes nothing in them
        for old in (sdk / 'lib' / lib.name, sdk / KIND / lib.name):
            if old.exists(): old.unlink(); shutil.copy(lib, old); new += 1
    shutil.copy(build / 'esp-idf/esp_system/ld/sections.ld', sdk / KIND / 'sections.ld'); shutil.copy(build / 'esp-idf/esp_system/ld/memory.ld', sdk / 'ld/memory.ld')
    was, now, all_ = header(stock / KIND / 'include/sdkconfig.h'), header(build / 'config/sdkconfig.h'), config(stock / 'sdkconfig')
    idf = {k for k in now} | set(NO)
    both = {k: v for k, v in was.items() if not (k in idf and k not in now)}; both.update({k: v for k, v in now.items() if k != 'IDF_INIT_VERSION'})
    text = '#pragma once\n' + ''.join(f'#define CONFIG_{k} {v}\n' for k, v in both.items())
    for place in (sdk / KIND / 'include/sdkconfig.h',): place.unlink(); place.write_text(text)
    for k in NO: all_.pop(k, None)
    all_.update({k: ('y' if v == '1' and k in YES else all_.get(k, v)) for k, v in now.items() if k not in all_ or k in YES}); (sdk / 'sdkconfig').unlink()
    (sdk / 'sdkconfig').write_text(''.join(f'CONFIG_{k}={v}\n' for k, v in all_.items()))
    print(new, 'libraries are new;', 'different from the ready-made settings:', sorted(k for k in set(was) | set(both) if was.get(k) != both.get(k) and not both.get(k, '').startswith('CONFIG_')))

if __name__ == '__main__': {'wish': wish, 'join': join}[sys.argv[1]](*map(pathlib.Path, sys.argv[2:]))
