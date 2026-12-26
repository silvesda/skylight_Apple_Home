# skylight_Apple_Home

Control your Philips Skylight directly through Apple Home, a local web app, or the **Waveshare ESP32-C6-Touch-LCD-1.47 (8 MB)**. Create custom daylight schedules with simulated sunrise and sunset, adjustable brightness and lighting scenes. No Home Assistant required. Bluetooth integration based on [Renzzauw/esphome-philips-skylight](https://github.com/Renzzauw/esphome-philips-skylight/tree/a7dd1cbcd295b407dee6b08415fde8dbe4878d7f).

[Deutsch · Installation und Tagesplan](docs/DE.txt) · [English · Update and schedule](docs/EN.md) · [Bluetooth sources and licences](#bluetooth-sources-and-licences)

The board pairs with one lamp as a second remote and runs the schedule even when your phone is off. This build targets the **1.47-inch, 172 × 320 touchscreen** model. Other boards, including the non-touch version, are unverified. The original remote stays intact.

**Deutsch** · Mit dem **Waveshare ESP32-C6-Touch-LCD-1.47 (8 MB Flash)** kannst du ein Philips Skylight in Apple Home einbinden. Über den Touchscreen oder die lokale Web-App stellst du ein, wann das Licht morgens heller wird, welche Szenen tagsüber laufen und wann es abends ausgeht. Der ESP32 steuert die Leuchte per Bluetooth und führt den Tagesplan selbständig aus. Die Originalfernbedienung bleibt unverändert. Du brauchst weder Home Assistant noch ein Relaismodul.

<img src="docs/home.png" width="285" alt="Home showing Relax at 18:05 with a red time marker"> <img src="docs/editor390.png" width="285" alt="Timeline editor with an eleven-hour bright period">

## Downloads · 0.5

- [Windows update and offline demos · EN / DE](https://github.com/silvesda/skylight_Apple_Home/raw/refs/heads/main/downloads/Skylight-C6-0.5-Windows.zip) for existing Skylight C6 installations. Extract the ZIP before opening the HTML files.
- [Full project ZIP for new boards](https://github.com/silvesda/skylight_Apple_Home/archive/refs/heads/main.zip) with the firmware and USB setup page. Read the [first installation guide](#first-installation-on-a-new-board) before flashing.

## Try it offline

Download the project ZIP, extract it and open [Demo-EN.html](downloads/Demo-EN.html) or [Demo-DE.html](downloads/Demo-DE.html) locally. These demos use simulated data. Open **Schedule → Timeline → pencil** to edit daylight and individual phases. Try the controls under Settings to simulate time passing.

## Update an existing Skylight C6

Use a data cable and Chrome or Edge on Windows. Open **downloads/Update-EN.html** or **downloads/Update-DE.html**. Choose the language you want for the touchscreen, web app and default Apple Home names. Follow the [update guide](docs/EN.md). The installer checks the existing firmware and creates a local backup before writing. Keep the backup private. The included restore tools return 0.5 to German 0.4.

Version 0.5 imports earlier schedules and keeps any running cycle on its original timing. **Daylight** is adjustable from 2 to 22 hours, plus two 30-minute Rest ramps. Relax, Refresh and Energize mirror each other around Focus. Individual edits rebalance nearby phases. The first start uses Central European local time. The clock syncs over NTP.

## First installation on a new board

Use only a factory-fresh **Waveshare ESP32-C6-Touch-LCD-1.47 with 8 MB flash**. The non-touch model and other lamps are unverified. Flashing a merged image overwrites existing application and device data. Use the updater above for an existing installation. Keep security protections enabled and stop if a check fails.

1. On Windows, install Python and connect the board. Find its port in Device Manager. From the extracted project root, replace COM5 below with that port. For German, change EN to DE in the filename.

   ```powershell
   py -m pip install "esptool>=5,<6"
   py -m esptool --chip esp32c6 --port COM5 flash-id
   ```

2. Confirm the board model and **8 MB** flash first. Only on a new board, run the following command.

   ```powershell
   py -m esptool --chip esp32c6 --port COM5 write-flash 0x0 skylight/Skylight-0.5-EN.bin
   ```

3. After the firmware starts, open [Setup.html](downloads/Setup.html) locally in Chrome or Edge. Select English or Deutsch and connect over USB. If local files are blocked, run `py -m http.server 8765 --bind 127.0.0.1 --directory downloads` and open http://127.0.0.1:8765/Setup.html on that computer.
4. Test the touchscreen. Have only your own Skylight ready to pair. Switching the lamp off at the wall for 15 seconds and then on opens the pairing window. Start pairing within two minutes. Confirm only if your lamp blinked. Pairing can displace an existing remote. Leave the lamp powered during identification.
5. Enter credentials for trusted 2.4 GHz Wi-Fi in Setup. They go to the ESP32 over USB. Reconnect after the restart. Request the temporary display of the Apple Home code. In Apple Home choose **+ → Add Accessory → More Options → Skylight C6**. Enter the code privately.
6. Tap App on the board. In Safari, scan the QR code or open http://skylight.local:8080/ and choose Share → Add to Home Screen. Keep the board powered.

**Local security.** The HTTP app has no password. Anyone who can reach it can control the light and schedule. Never expose port 8080 to the internet. For remote access, use Apple Home with a home hub. Keep personal flash backups, network details and pairing codes out of shared files.

## Deutsch · Erste Einrichtung

Die Anleitung in [DE.txt](docs/DE.txt) beschreibt das Update. Für ein fabrikneues Waveshare ESP32-C6-Touch-LCD-1.47 mit 8 MB gelten die Befehle oben. COM5 durch den tatsächlichen Port ersetzen und für Deutsch `Skylight-0.5-DE.bin` wählen. Der Schreibbefehl überschreibt Gerätedaten. Für eine bestehende Installation den Update-Assistenten verwenden.

Öffne danach die lokale Datei **downloads/Setup.html** in Edge oder Chrome und wähle Deutsch. Die Seite führt durch den Touch-Test, das Koppeln der Leuchte, das WLAN und Apple Home. Nur die eigene Leuchte in den Kopplungsmodus bringen. Eine bestehende Fernbedienung kann ihren Platz verlieren. Im Heimnetz hat die Web-App keine Anmeldung. Keine Portweiterleitung einrichten.

## Development

The German sketch is in `skylight/Skylight`. The English generator uses the same firmware logic. The web app, status handling, installer and timeline use local assets. The tests simulate USB, the lamp and the mobile browser. Confirm behaviour on hardware before relying on automations.

Build with Arduino CLI 1.6.1, ESP32 core 3.3.8, HomeSpan 2.1.8, Python 3 with Pillow, DejaVu Sans and Node.js. Run from the project root on Linux. Keep the original binaries for rollback and update identification. A locally built image may have a different checksum from an earlier build.

```sh
(cd skylight && python3 font.py && python3 app/build.py)
cp skylight/Skylight-Demo.html downloads/Demo-DE.html
python3 tools/english.py
board=esp32:esp32:esp32c6:CDCOnBoot=cdc,FlashMode=dio,FlashSize=8M,PartitionScheme=default_8MB
arduino-cli compile --fqbn "$board" --build-path .work/build-de skylight/Skylight
arduino-cli compile --fqbn "$board" --build-path .work/build-en .work/en/Skylight
python3 tools/image.py .work/build-de de
python3 tools/image.py .work/build-en en
(cd esp-check && npm ci && node build-assist.mjs)
python3 tools/verify.py
```

Run the native tests with g++ and the UI tests with Python Playwright and Chromium installed at /usr/bin/chromium.

```sh
(cd skylight && bash test.sh && node tests/interpret.js && python3 tests/network.py)
python3 skylight/app/test_app.py
python3 .work/en/app/test_app.py
(cd esp-check && python3 test_setup.py && python3 test_assist.py normal alternate installed foreign filebad)
(cd esp-check && LANGUAGE_SKY=EN ROLLBACK=1 python3 test_assist.py normal alternate installed foreign)
```

## Bluetooth sources and licences

The pairing sequence, on/off commands, dimming steps and scene selection are based on [Renzzauw/esphome-philips-skylight at revision `a7dd1cb`](https://github.com/Renzzauw/esphome-philips-skylight/tree/a7dd1cbcd295b407dee6b08415fde8dbe4878d7f/components/skylight_mesh). The ESP32 generates the Bluetooth messages locally from that implementation. The download contains no recordings of a personal remote.

- [radio.h](skylight/Skylight/radio.h) adapts the transport to Arduino and NimBLE. After pairing, routine commands target the selected lamp.
- [mesh_crypto.cpp](skylight/Skylight/mesh_crypto.cpp) and [mesh_crypto.h](skylight/Skylight/mesh_crypto.h) are unchanged from that revision. The [original MIT licence](skylight/licenses/Renzzauw.txt) is included.
- The optional status test also draws on [jphelan82’s Skylight protocol notes](https://github.com/jphelan82/ha-philips-skylight/blob/main/docs/PROTOCOL.md#other-standard-lighting-messages) and the [Bluetooth SIG Mesh Model specification](https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/MMDL_v1.1/out/en/index-en.html). The current scene in the app is based on the schedule or the last command. Only power on/off has confirmed lamp feedback.

[HomeSpan](https://github.com/HomeSpan/HomeSpan) provides Apple Home support. Original contributions to this project use the [MIT licence](LICENSE). See [third-party notices](skylight/licenses/notes.txt) and the licences in each installer. This independent project is unaffiliated with Philips, Signify, Apple or Waveshare.
