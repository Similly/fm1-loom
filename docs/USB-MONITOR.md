# LOOM-8 0.44-USB6 für den M-VAVE FM-1

**Experimentell.** USB6 wurde im Simulator und mit der Paketprüfung geprüft. Der Praxistest am FM-1 steht aus. Nur für Standardgeräte mit LOOM-8. Vor dem Update Projekte und Samplebank extern sichern.

Im [Web Studio](https://similly.github.io/loom-companion/app/) unter **Arrange → FM-1 project editor** das gespeicherte Projekt auch während der Wiedergabe öffnen. REC vorher deaktivieren. Live sendet Noten, Locks und MOD ins RAM. Follow FM-1 folgt Spur und Pattern. Auto-Save kann nach dem Stoppen speichern. USB6 enthält die Mixer-Rückmeldung und Szenenvorschau von USB4. Über USB-MIDI lassen sich Noten, COND, Song, Szenenzuweisungen, Locks und MOD bearbeiten. Save to FM-1 bei gestopptem Transport speichert den gesamten aktuellen Slot einschließlich anderer Änderungen. [Anleitung](https://similly.github.io/loom-companion/app/guide.html?lang=de#editor)

Dieser inoffizielle Build erweitert [LOOM-8 von Charles Vestal](https://github.com/charlesvestal/fm1-loom/tree/6629783) um Stereo-Wiedergabe über USB. Er ist für das **Standardmodell mit LOOM-8** vorgesehen. Die SD-Variante behält ihre bisherige USB-Konfiguration.

## Am Mac installieren

1. Stoppe den Sequencer und speichere dein Projekt. Verbinde den FM-1 per USB-Datenkabel mit dem Mac. Unter **GLO → SEL → SETTINGS** muss **USB PORT** auf **standard** stehen.
2. Erstelle in Chrome oder Edge ein [vollständiges Backup einschließlich Samples](https://charlesvestal.github.io/fm1-loom/backup/). Prüfe, dass die Datei gespeichert wurde. Schließe danach den Backup-Tab und andere Programme, die den FM-1 verwenden.
3. Öffne im vorbereiteten Projektordner **Install-USB-Monitor.command** per Doppelklick. Bei einem neuen Checkout musst du zuerst das Paket wie unten beschrieben bauen. Der reguläre LOOM-8-Webinstaller installiert die Originalversion.
4. Überprüfe das angezeigte Gerät. Bestätige mit **y** und der Eingabetaste. Lass den FM-1 bis zum Ende des Updates einschließlich Neustart und Ressourcenübertragung angeschlossen.
5. Prüfe unter **SETTINGS**, ob **VERSION 0.44-USB6** und **USB RETURN** erscheinen. Die numerische Update-Kennung entspricht 0.44. Das Menü zeigt, welche Variante läuft.

Für den Rückweg zur Standardfirmware sichere deine Daten erneut und verwende den [Originalinstaller](https://charlesvestal.github.io/fm1-loom/install/). Behalte das vor dem Wechsel angelegte Backup.

## Spielen und aufnehmen

- Drehe **MASTER** zuerst herunter. Verbinde das entsperrte iPhone per USB-Datenkabel mit dem FM-1 und stecke den Kopfhörer in den FM-1. Lass **USB PORT** auf **standard** und **BT AUDIO** auf **off**. Bei einer Stromwarnung hilft ein versorgter USB-Hub.
- Öffne den Companion und spiele ein Pad. Starte dann den Beat am FM-1 und drehe **MASTER** langsam hoch. Falls der Ton am iPhone bleibt, prüfe die Audioausgabe in iOS, trenne andere Audioausgänge und öffne die App nach dem Verbinden erneut.
- Wähle **GLO → SEL → SETTINGS → USB RETURN**. Mit **ALGORITHM** regelst du den iPhone-Anteil von stumm bis 100 % in Schritten von 5 %. Beim Start sind es 50 %. Ein Projektwechsel behält den Pegel bei. Bei Verzerrungen reduziere die Pegel beider Quellen vor der Summe.
- Für den gemeinsamen Start stellst du am FM-1 **CLOCK** auf **send**, aktivierst die Clock unter **Play** im Companion und drückst am FM-1 **PLAY**. Der USB-Audiopuffer kann einen hörbaren Versatz verursachen. Die tatsächliche Latenz am iPhone ist noch ungemessen.
- **USB AUDIO** bestimmt die Aufnahme. Der FM-1 sendet seinen eigenen Mix auf 1–2 und die acht Spuren auf 3–10. In der Einstellung **stereo** bleiben die Einzelspuren stumm. Der Kopfhörermix mit dem iPhone wird lokal gebildet. Für einen gemeinsamen Mitschnitt musst du die iPhone-Spur separat aufnehmen oder den analogen Ausgang mitschneiden.

## Spurrückmeldung und Instrumente

Unter **Play** links auf den Instrumentennamen tippen und **FM-1 · Aktiver Spur folgen** wählen. Gib jeder Spur einen eigenen MIDI-Kanal. Die Einstellung **Follows Conductor** pro Spur am FM-1 kontrolliert, wie sich das dort gespeicherte Pattern an die Harmonie anpasst. Der zusätzliche App-Bass pausiert für geführte Spuren.

### COND spielen und aufnehmen

Wähle am FM-1 mit ALGORITHM nach T8 **COND**. Mit **EDIT** stellst du am Gerät Tonart, Skala und über Regler 3 die **Hear**-Spur zum Vorhören ein. Spiele auf dem iPhone eine Akkordtaste. Mit **REC + PLAY** schreibst du live auf COND, mit **REC** im Stillstand Schritt für Schritt. Eine gehaltene Taste bleibt bis zum Loslassen aktiv. Der letzte Akkord bestimmt danach weiter die Harmonie.

Wenn **COND → EDIT → Follow** eine Spur als Führung hat, pausieren die COND-Steps. Das iPhone spielt dann diese Instrumentenspur per MIDI. Zum direkten Schreiben auf COND deaktiviere die Führung am FM-1. Eine feste Zielspur in der App bleibt auch bei einem Wechsel am FM-1 ausgewählt.

### USB-Protokoll

Die App abonniert mit `F0 7D 50 44 05 F7` die Kanal- und Instrumentenmeldungen sowie den Conductor. Die Nachricht `F0 7D 50 44 06` enthält anschließend die COND-Auswahl (0/1), Tonika (0–11), Skala gemäß BS_MAJOR bis BS_CHROMATIC, Führung und Hear (0 aus, sonst 1–8), Szene ab 1, Aufnahme (0 aus, 1 bereit, 2 live), acht Modi gemäß BM_NO bis BM_DEGREE, vier Akkordnoten (0 leer) und `F7`. Sie kommt bei Änderungen.

`F0 7D 50 44 07 n1 n2 n3 n4 F7` ersetzt die gehaltenen COND-Tasten. Bis zu vier aufsteigende MIDI-Noten ab 1, rechts mit Nullen gefüllt. Vier Nullen lassen los. Nur bei gewähltem COND ohne Führung und bestehendem Abo aktiv. Der Companion wiederholt gehaltene Tasten alle 500 ms. Identische Pakete erzeugen keinen neuen Anschlag. Nach zwei Sekunden ohne Erneuerung, bei USB-Trennung oder beim Wechsel von Ziel oder Hear gibt die Firmware die Tasten frei.

Die App abonniert die erweiterte Rückmeldung pro USB-Verbindung mit `F0 7D 50 44 03 F7`. Die Antwort beim Verbinden und bei Änderungen hat 39 Bytes. Nach `F0 7D 50 44 04` folgen die gewählte Spur (1–8), acht Gruppen zu je vier Bytes in Spurreihenfolge und `F7`. Jede Gruppe enthält Kanal (1–16), Engine mit Mono-Flag (Bit 6), erste Kit-Note oder Sample-Grundton und Anzahl (11 Kit-Pads, Slice-Anzahl, 1 für ein geladenes Sample, sonst 0).

Für ältere Apps bleibt das bisherige Protokoll erhalten. Die App abonniert die Spurauswahl pro USB-Verbindung mit `F0 7D 50 44 01 F7`. Der FM-1 antwortet beim Verbinden und bei Änderungen mit `F0 7D 50 44 02 cc F7`. Dabei ist `cc` der Kanal von 1 bis 16 oder 0 bei deaktivierter Weiterleitung.

## Technik und Prüfungen

Der Standardbuild nutzt den Stereo-Rückweg von fm1-base mit 44,1 kHz und 16 Bit. Der Treiber mischt die Wiedergabe nach der Aufnahme hinzu. USB-MIDI bleibt aktiv. Für den 8-KiB-Wiedergabepuffer zeichnet die Oberfläche in 32 statt 40 Zeilen pro Durchgang. Zwei bisher in den RAM kopierte Funktionen laufen aus dem Flash. Die Speichergrenzen, der tiefe Aufnahmepuffer und die Aufteilung des Projektspeichers bleiben erhalten.

Getestet sind die USB-Deskriptoren, der digitale Mixer, der Regler im Simulator und das Update mit einem simulierten FM-1. Ein Test am Gerät steht aus. Prüfe vor einem Live-Einsatz den gleichzeitigen Betrieb von USB-MIDI, Samples und Aufnahme, insbesondere bei hoher DSP-Last.

## Aus dem Quellcode bauen

Die Toolchain und die Abhängigkeiten stehen in [BUILDING.md](../BUILDING.md). Verwende den Branch `usb-monitor` mit seinen Submodulen. Das Skript für macOS erwartet ein lokal gebautes Paket im Ordner `build/usb-monitor` und sein eigenes Python-Environment.

```sh
git submodule update --init --recursive
./build.sh --release 0.44-usb6
mkdir -p build/usb-monitor
cp app/build/loom-0.44-usb6.fwsc app/build/loom-0.44-usb6-res.bin build/usb-monitor/
(cd build/usb-monitor && shasum -a 256 loom-0.44-usb6.fwsc loom-0.44-usb6-res.bin > SHA256SUMS)
python3 -m venv build/installer
build/installer/bin/python -m pip install mido python-rtmidi
./Install-USB-Monitor.command --check
```

Der letzte Befehl prüft die lokalen Dateien ohne Verbindung zum Gerät. Die Installation startet über `./Install-USB-Monitor.command` mit einer Bestätigung. Für die Tests einschließlich Update kopiere das neu gebaute Paket nach `app/build/loom.fwsc` und führe `sh tests/run_tests.sh` aus.
