/* SPDX-License-Identifier: MPL-2.0
 * Host test of the device mixer and descriptors with LOOM-8's deep ten-channel
 * recording ring and simultaneous stereo playback. See base/tests/uac_mix_test.c. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#define FELUCCA_UAC 1
#define FELUCCA_UAC_OUT 1
#define FELUCCA_UAC_CH 10
#define FELUCCA_UAC_DEEP 1
#define FELUCCA_UAC_48K 0
#define FELUCCA_UAC_AS_FIRST 1
#define FELUCCA_UAC_MIDI_LAST 1
#define FELUCCA_UAC_STALL_POLLS 200u
#define HALF_FRAMES 256u
#define FELUCCA_UAC_CLOCK() 0u
static void fm1_delay_ms(uint32_t ms) { (void)ms; }
#include "usb.c"
#include "../../base/device/uac_mix.h"

static void descriptors(void)
{
    unsigned sub = 0, channels = 0, capture = 0, playback = 0, midi = 0;
    for (unsigned i = 0; i < sizeof CFG_DESC_PLAIN;) {
        const uint8_t *d = CFG_DESC_PLAIN + i;
        assert(d[0] >= 2 && i + d[0] <= sizeof CFG_DESC_PLAIN);
        if (d[1] == 4) {
            sub = d[6];
            channels = 0;
        } else if (sub == 2 && d[1] == 0x24 && d[2] == 2) {
            channels = d[4];
            assert(d[5] == 2 && d[6] == 16 && d[7] == 1);
            assert((d[8] | d[9] << 8 | d[10] << 16) == 44100);
        } else if (d[1] == 5 && sub == 2) {
            if (d[2] & 128) capture = channels;
            else playback = channels;
        } else if (d[1] == 5 && sub == 3) {
            midi |= d[2] & 128 ? 1 : 2;
        }
        i += d[0];
    }
    assert(capture == 10 && playback == 2 && midi == 3);
}

static void block(unsigned master, unsigned level, int full, int playing)
{
    int32_t out[HALF_FRAMES * 2];
    unsigned gain = master * master >> 12;
    unsigned local = full ? 4096 : gain;
    unsigned ret = playing ? (gain * level >> 12) : 0;
    usb.config = uac.alt = uac.flowing = 1;
    uo.alt = playing;
    uo_w = uo_r + UO_TGT;
    uac_render_start();
    assert(uac.feed);
    unsigned start = ua_w, read = uo_r;
    for (unsigned i = 0; i < HALF_FRAMES; ++i) {
        out[2*i] = 100 * (int)local;
        out[2*i+1] = -50 * (int)local;
        uint32_t run;
        int16_t *track = uac_ch_frame(i, &run);
        for (int c = 0; c < 8; ++c) track[c] = 123 + c;
    }
    uac_mix(out, HALF_FRAMES, gain, master, full, level, 0);
    assert(ua_w == ua_add(start, HALF_FRAMES));
    /* Rate matching at 44.1 kHz consumes 255 or 256 host frames per block. */
    unsigned consumed = uo_r - read;
    assert(playing ? (consumed == HALF_FRAMES || consumed == HALF_FRAMES - 1) : !consumed);
    for (unsigned i = 0; i < HALF_FRAMES; ++i) {
        const int16_t *s = ua_ring[(start + i) % UA_N];
        assert(s[0] == 100 * (int)local / 256 && s[1] == -50 * (int)local / 256);
        for (int c = 0; c < 8; ++c) assert(s[2+c] == 123+c);
        assert(out[2*i] == 100 * (int)gain - 20 * (int)ret);
        assert(out[2*i+1] == -50 * (int)gain + 10 * (int)ret);
    }
    ua_r = ua_w;
}

int main(void)
{
    descriptors();
    for (unsigned i = 0; i < UO_N; ++i)
        uo_ring[i] = (uint16_t)-320 | (160u << 16);
    for (unsigned i = 0; i < 32; ++i) {
        unsigned master = i % 2 ? 4096 : 2048;
        block(master, 2048, 0, 1);
        block(master, 4096, 1, 1);
        block(master, 0, 1, 1);
        block(master, 4096, 0, 0);
    }
    puts("USB MIDI, 10 in / 2 out, stereo sum, MASTER, mute, stop, isolated recording OK");
}
