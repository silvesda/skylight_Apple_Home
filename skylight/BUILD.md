# Skylight C6 0.5

Der USB-Assistent ist für die bekannten Images 0.3, 0.3-Test, 0.4 und
die andere Sprache von 0.5 auf dem Waveshare ESP32-C6-Touch-LCD-1.47
mit 8 MB ausgelegt. Die Anleitungen liegen im Ordner docs.

## Firmware und Webzugriff

Die Web-App ist im ESP32 eingebettet. HomeSpan setzt skylight.local als
mDNS-Namen derselben Bridge. Die Reihenfolge der Apple-Home-Geräte bleibt
erhalten. Taste 6 führt lokal die Planfortsetzung aus. Die Funkschicht
akzeptiert keinen Auto-Rhythm-Befehl von dieser Taste.

Das Profil enthält vier Viertelstundenwerte für eine Tageshälfte. Focus
besteht aus zwei Hälften. Der aktive und der nächste Ablauf bleiben getrennt.
Bei der ersten Verwendung lädt die Firmware den alten Plan aus day2.
Neue Einstellungen liegen unter day3. Bei «Fortsetzen» bleibt der Zeitbezug
des aktiven Durchlaufs bestehen. Für den Wiedereinstieg in einen aktivierten
Tagesplan wird der letzte Start nach Schweizer Ortszeit ermittelt. Ein
Durchlauf darf über Mitternacht reichen. Der Dialekt der USB-Steuerung
bleibt erhalten, wobei KEY 6 neu die Planfortsetzung anfordert.

Das Webinterface verzichtet auf Konten, Verbindungscodes und Sitzungstoken.
Es ist ausschliesslich für ein vertrautes Netz ohne Portfreigabe gedacht.
Die Schaltbefehle erfordern einen festen Header und einen passenden Host.
Wenn der Browser einen Origin mitsendet, muss er mit der lokalen Seite
übereinstimmen. Diese Prüfungen dienen dem Schutz gegen fremde Webseiten.
Jeder erreichbare lokale Client kann die Steuerung verwenden. Die frühere
Freigabe wird beim Update als Ja/Nein übernommen. Der frühere Schlüssel
wird nicht zur Anmeldung verwendet. Der physische Schalter am Display kann
den gesamten Webdienst deaktivieren. Daten zum Apple-Home-Pairing bleiben
von der Änderung getrennt.

HomeSpan steuert die WLAN-Wiederverbindung mit Wartezeiten von 5 bis 30 s.
Der HTTP-Dienst startet nach einem Verbindungswechsel erneut. Alle 15 s wird
eine Arbeitsmeldung im HTTP-Task angefordert. Bei ausbleibenden Meldungen
versucht der ESP32 den Dienst neu zu starten. Der Stopp erfolgt in einem
separaten Task, damit die Bedienung und der Zeitplan weiterlaufen können.
Ein komplett blockiertes Betriebssystem, Routerausfall oder fehlender Strom
lassen sich dadurch nicht beheben.

## Welche Antworten untersucht werden

Der Test in der Web-App ist eine kurze, manuell gestartete Abfrage. Er benutzt
das vorhandene Bluetooth-Modul und die bestehende Bindung. Er sendet nur an die
gespeicherte Unicast-Adresse und akzeptiert nur gültige Antworten der gebundenen
Leuchte an diesen ESP32 im aktiven Zeitfenster. Steuerbefehle haben Vorrang.
Bei einem Lichtbefehl des ESP32 wird die laufende Aufnahme verworfen. Eine
Änderung mit der Originalfernbedienung während einer Abfrage kann der ESP32
nicht ausschliessen. Deshalb ist eine stabile Lichtphase wichtig.

| Mesh-Modell | Get | Status | Zur Anzeige verwendete Felder |
|---|---|---|---|
| Generic OnOff | 8201 | 8204 | Aktueller Schaltzustand |
| Light Lightness | 824B | 824E | Helligkeitswert |
| Light CTL | 825D | 8260 | Helligkeitswert und Farbtemperatur |
| Light CTL Temperature | 8261 | 8266 | Farbtemperatur |
| Scene | 8241 | 5E | Aktuelle Standardszene bei Statuscode 0 |

Die Zahlen sind hexadezimal. Die Werte werden aus den Feldern für den
gegenwärtigen Zustand gelesen. Bei einer ausstehenden Änderung erscheint
ein Hinweis. Pro Abfrage sind maximal zwei Versuche pro Modell mit einem
Antwortfenster von je 2,2 Sekunden und insgesamt 27 Sekunden vorgesehen.
Die normale An/Aus-Abfrage bleibt unabhängig. Empfangsfehler im Test verändern
ihren Erreichbarkeitszähler nicht. Bei einer regulären Schaltabfrage oder
einem Übergang kann der Test länger dauern oder abbrechen.

Eine Antwort beweist nur, dass ein Modell einen Wert zurückliefert. Auch
eine veränderte Nummer nach einer Taste belegt keine dauerhafte Zuordnung
zu Philips-Szenen. Eine gleichbleibende Antwort kann ein interner Wert
sein. Keine Antwort kann auch mit Funkverlusten oder einer anderen
Geräteausführung zusammenhängen. Der Test fragt ausschliesslich das bereits
gekoppelte Element ab. Die Tabelle ist im RAM des ESP32, für die in der App
angemeldeten Geräte im vertrauenswürdigen lokalen Netz sichtbar und wird
beim Neustart verworfen. Die Web-App verwendet lokales HTTP auf Port 8080.

## Grundlagen

- [Skylight-Protokoll und Messungen an einem anderen Panel](https://github.com/jphelan82/ha-philips-skylight/blob/main/docs/PROTOCOL.md#other-standard-lighting-messages)
- [ESPHome-Projekt](https://github.com/Renzzauw/esphome-philips-skylight)
- [Bluetooth SIG Mesh Model 1.1](https://www.bluetooth.com/wp-content/uploads/Files/Specification/HTML/MMDL_v1.1/out/en/index-en.html)
- [Espressif Mesh Opcodes](https://github.com/espressif/esp-idf/blob/master/components/bt/esp_ble_mesh/api/esp_ble_mesh_defs.h)

## Eigener Build

Arduino CLI 1.6.1, Arduino ESP32 3.3.8, HomeSpan 2.1.8, Python 3 und Node.js.
Die Projektanleitung beschreibt die beiden Sprachversionen und den Build.
Das Rückkehrprogramm installiert die ursprüngliche deutsche 0.4.
Neue Builds können abweichende Prüfsummen haben. Bewahre die zum
jeweiligen Update gehörende Rückkehrdatei auf.

Die selbständigen HTML-Seiten prüfen vor dem Update das Gerät, die bekannte
Startkonfiguration, das vorhandene Programm und die gespeicherte lokale
Sicherung. Sie schreiben anschliessend nur ab 0x10000 in den Programmteil
und prüfen das Ergebnis. Es findet kein vollständiges Löschen des Flash statt.

## Tests

Die C++-Tests prüfen Sendeziele, Dekodierung, Timeout, Bedienung, Zeitplan und
Web-API mit simuliertem Transport. Browser-Tests verwenden Python, Playwright
und Chromium unter /usr/bin/chromium. Der simulierte USB-Port prüft unter
anderem das Ziel des Schreibvorgangs und den Inhalt nach Dekompression.
Die Tests ersetzen den Praxistest mit dem eigenen Panel nicht.

```sh
cd skylight
bash test.sh
node tests/interpret.js
python3 tests/network.py
python3 app/test_app.py
cd ../esp-check
python3 test_assist.py
ROLLBACK=1 python3 test_assist.py normal testver installed foreign
```
