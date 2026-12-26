# Skylight C6 0.5 · Windows and iPhone

Use a Waveshare **ESP32-C6-Touch-LCD-1.47 with 8 MB flash** and a USB data cable. This project is experimental. The English and German editions use the same Central European time zone, including daylight saving time.

The board connects one Philips Skylight to Apple Home. The local web app and touchscreen let you choose scenes, dim the light and schedule sunrise, daylight and sunset. The ESP32 runs the schedule independently of your phone. Use the 172 × 320 touchscreen model. No Home Assistant server is required.

## Bluetooth command source

The ESP32 generates pairing, power, dimming and scene messages locally using the commands from [Renzzauw/esphome-philips-skylight](https://github.com/Renzzauw/esphome-philips-skylight/tree/a7dd1cbcd295b407dee6b08415fde8dbe4878d7f) under the MIT licence. This project adapts the transport to Arduino and NimBLE. The optional status test also references [jphelan82’s protocol notes](https://github.com/jphelan82/ha-philips-skylight/blob/main/docs/PROTOCOL.md) and the Bluetooth Mesh Model specification.

## Update an existing board

1. Extract the ZIP. Close other serial tools and USB tabs. Connect the board directly to your Windows computer. Restarting can reapply a running scene.
2. Open **Update-EN.html** in Edge or Chrome. Choose **Check ESP32 and back up** and select the Espressif USB JTAG/serial port. If the bootloader does not answer, unplug the board and hold BOOT while reconnecting it for two seconds. Release BOOT and select the new port.
3. Save a new 8 MiB backup. If prompted, select the saved file for comparison. **Keep your backup private.** It may contain Wi-Fi credentials, Apple Home pairing material and device identifiers.
4. Leave the cable connected until the installer confirms OK4. OK3 means the selected build was already installed. If the display stays dark, briefly press RESET after completion. If verification fails, keep the backup and note the status code. Avoid a factory installation on a configured board.
5. Open **App** on the touchscreen. Scan the QR code from an iPhone on the same network or visit http://skylight.local:8080/ in Safari. You can also use the IP address and port shown on the display. Tap Share → Add to Home Screen. If offered, enable Open as Web App. Reload old tabs and check **Settings** for version 0.5.

The updater accepts this project's original 0.3, status test, 0.4 and other-language 0.5 builds. It checks the chip, flash layout, application and local backup before writing the application at 0x10000. Keep the matching restore tool. Restore-0.4-EN.html installs German 0.4. Each version reads its own schedule after the first migration. Check the daily switch and start time after each change.

## Edit the schedule

Open **Schedule** and tap the pencil next to **Timeline**. Check the colour bar and times before tapping **Save schedule**. On the board, open Schedule → Timeline → Edit, change durations in hours and minutes, tap Apply and then Save.

- **Daylight** runs from 2 to 22 hours in 30-minute steps. Add 30 minutes of Rest at each end for sunrise and sunset. The default starts at 06:30, reaches daylight at 07:00 and ends at 19:30.
- Relax, Refresh and Energize each occur twice. Change each duration by 15 minutes per side. Focus changes by 30 minutes. Neighbouring phases absorb the difference. Changing daylight adjusts Focus first and then the longest pair if needed.
- Starting from the default, tap minus four times for Energize. The 12 hours then contain Relax 1 h, Refresh 1 h 30 min, Energize 1 h, Focus 5 h and the reverse sequence. Set daylight to 11 h for a 4 h Focus phase and lights out at 18:30.
- Changes take effect at the next start. **Wake up** starts the saved plan immediately from Rest. **Bedtime** dims an already lit lamp for 30 minutes and turns it off. Both replace the current run.
- A manual selection lasts until the next phase. **Resume schedule** reapplies the current phase. Switching off ends the run. Resuming inside a daily window can turn the light on again. Outside that window, use Wake up. Check any Apple Home automation that previously used Auto Rhythm. That switch now resumes the schedule.

## Privacy and status

The HTTP web app has no login. Anyone who can reach the ESP32 can control the light and edit the schedule. Use trusted Wi-Fi only. Never forward port 8080. Disable web access on the display when unnecessary. For remote control use Apple Home with a home hub.

The clock synchronises via NTP after connecting to Wi-Fi. Once synchronised, it continues during outages while the board stays powered. Elapsed phase lengths are preserved across daylight saving changes. Brightness is adjusted in relative steps. Power has lamp feedback. The last scene and timeline show command history and the plan. The original remote may change the scene independently. The optional status test compares readings without treating them as confirmed brightness or colour measurements.

Demo-EN.html works offline with simulated data. Setup.html is for initial configuration only.
