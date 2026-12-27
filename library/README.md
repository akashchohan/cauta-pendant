# Libraries that can sleep

The ready-made libraries of the Arduino boards "esp32" 4.0.0 come without the chip's light sleep. With the ones built here the pendant sleeps between two moments while it is dark, see [how it works](../docs/how-it-works.md#battery). It is optional: `pendant/flash.sh` takes them if they are there and says so if not.

Once, about 6 GB from Espressif:

```bash
git clone --depth 1 -b v6.1.1 --recurse-submodules --shallow-submodules https://github.com/espressif/esp-idf.git ~/esp/esp-idf
```

```bash
cd ~/esp/esp-idf && ./install.sh esp32s3 && python3 tools/idf_tools.py install cmake ninja
```

If the download complains about certificates, put `SSL_CERT_FILE=/etc/ssl/cert.pem` before the command. Then:

```bash
./library/build.sh
```

It takes one to a few minutes and writes to `~/esp/cauta-libs`. Arduino's own files are not changed. `settings.py` holds the list of what is switched on and off, and why. To go back, for one time or for good:

```bash
PENDANT_LIBS=/none ./pendant/flash.sh
```

The closed part of the radio and the encryption library stay the ready-made ones. After an update of the Arduino boards this has to be built again; `build.sh` stops when the versions do not match.
