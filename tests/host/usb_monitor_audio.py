# SPDX-License-Identifier: MPL-2.0
"""Play a test signal over a running LOOM-8 beat and compare with a dry run."""
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "base/tests"))
from host_usb_audio_test import run, wav_read, wav_write


def render(exe, out, master, full, play):
    script = f"""master {master}
wait 300
tapkey w0
tapkey w4
tapkey w8
tapkey w12
tap GLO
tap SEL
row USB AUDIO
turn ALGO {1 if full else -1}
wait 200
tap HOME
wait 100
tap PLAY
expect playing 1
wait 100
expect usb_play_gain 2048
expect usb_audio_full {full}
wav out.wav
usbwav rec.wav
"""
    if play:
        script += "usb_play usb_in.wav\n"
    run(exe, out, script + "wait 700\nusbwavstop\nwavstop\n")
    rec = wav_read(out / "rec.wav")
    assert rec[0] == 10 and any(frame[2] for frame in rec[2]), "track one should play"
    return rec, wav_read(out / "out.wav")[2]


def main(exe, out):
    out.mkdir(parents=True, exist_ok=True)
    signal = [(4000 if i % 80 < 40 else -4000, -2000 if i % 50 < 25 else 2000) for i in range(22050)]
    wav_write(out / "usb_in.wav", signal)
    for full in (0, 1):
        for master in (2048, 4096):
            dry, local = render(exe, out, master, full, False)
            recorded, mix = render(exe, out, master, full, True)
            assert dry == recorded, "USB return leaked into recording"
            diff = [(c-a, d-b) for (a, b), (c, d) in zip(local, mix)]
            start = next(i for i, frame in enumerate(diff) if frame != (0, 0))
            gain = 0.5 * (master / 4096) ** 2
            error = max(abs(diff[i+start][c] - frame[c]*gain)
                        for i, frame in enumerate(signal) for c in (0, 1))
            assert error <= 3, error  # conversion to 16-bit WAV truncates both renders
            print(f"MASTER {master}, full {full}: 10 identical channels, stereo sum max error {error}")


if __name__ == "__main__":
    main(Path(sys.argv[1]).resolve(), Path(sys.argv[2]).resolve())
