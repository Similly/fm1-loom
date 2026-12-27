#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# Run in a checkout with the firmware package prepared as in docs/USB-MONITOR.md.
set -eu
cd "$(dirname "$0")"
PY=build/installer/bin/python
DIR=build/usb-monitor
FW="$DIR/loom-0.44-usb3.fwsc"
if [ ! -x "$PY" ] || [ ! -f "$DIR/SHA256SUMS" ]; then
    echo "Installer oder Paket fehlt. Siehe docs/USB-MONITOR.md."
    exit 1
fi
(cd "$DIR" && shasum -a 256 -c SHA256SUMS)
"$PY" - "$FW" <<'PY'
import sys
sys.path.insert(0, "base/tools")
import mido, rtmidi, fm1_install, fm1_resources
product, _, _ = fm1_install.load_package(sys.argv[1], False)
if product != "FM-1_10004400":
    sys.exit("Unerwartete Firmware. Installation abgebrochen.")
print("LOOM-8 0.44-USB3 · FM-1 Standard · inoffizieller Build")
PY
case "${1:-}" in
    --check) exit 0 ;;
    "") ;;
    *) echo "Aufruf ohne Parameter oder mit --check"; exit 2 ;;
esac
echo "Nur für LOOM-8 Standard. Bei LOOM-8 SD hier abbrechen."
echo "Projekte speichern, Backup inklusive Samples erstellen und den Backup-Tab schließen."
echo "FM-1 mit einem USB-Datenkabel am Mac anschließen. USB PORT auf standard stellen."
echo "Während des Updates angeschlossen lassen. Erst y und Enter am Install-Prompt startet den Schreibvorgang."
"$PY" base/tools/fm1_install.py "$FW"
echo "Nach dem Neustart unter GLO → SEL → Settings den Eintrag USB RETURN prüfen."
