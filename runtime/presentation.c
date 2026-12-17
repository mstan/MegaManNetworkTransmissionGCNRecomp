/* SPDX-License-Identifier: MIT */
#include "backend/native_function_abi.h"
#include "gcnllr/native_ui_view.h"
#include <math.h>

static u32 read32(DrNativeCpu *cpu, u8 *mem, u32 address) {
    return dr_native_memory_read(cpu, mem, address, 4, true, cpu->work);
}

static float scalar(DrNativeCpu *cpu, u8 *mem, u32 address) {
    const u32 bits = read32(cpu, mem, address);
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static void store(DrNativeCpu *cpu, u8 *mem, u32 address, float value) {
    u32 bits;
    memcpy(&bits, &value, sizeof bits);
    if (read32(cpu, mem, address) != bits)
        dr_native_memory_write(cpu, mem, address, 4, bits, true, cpu->work);
}

/* The perspective setup at 801D91C4 stores the original lens aspect at
 * +F4, projection at +20 and eight clipping corners at +11C. Both draw
 * paths upload the camera here before transforming those corners. Derive
 * X from untouched Y each time so a resize never compounds the scale. */
void mmnt_camera(DrNativeCpu *cpu, u8 *mem) {
    const float ratio = dr_native_ui_view_pixel_aspect(640, 480);
    const u32 camera = cpu->gpr[3];
    /* Off never touches the camera. After widening, a return to 4:3
     * must restore the lens even if the game reused the same camera. */
    static bool widened;
    if ((!widened && !(ratio > 1.f)) || !(ratio > 0.f) || camera < 0x80000000u ||
        camera > 0x81800000u - 0x17cu || (camera & 3u) ||
        read32(cpu, mem, camera + 0x118) != 1) return;

    const float aspect = scalar(cpu, mem, camera + 0xf4);
    const float vertical = scalar(cpu, mem, camera + 0x34);
    if (!(aspect > 0.f && vertical > 0.f && isfinite(aspect) && isfinite(vertical))) return;
    widened = true;
    const float width = aspect * (ratio > 1.f ? ratio : 1.f);
    store(cpu, mem, camera + 0x20, vertical / width);
    for (unsigned i = 0; i < 8; ++i) {
        const u32 corner = camera + 0x11c + i * 12;
        const float y = scalar(cpu, mem, corner + 4);
        store(cpu, mem, corner, (i % 4 == 0 || i % 4 == 3 ? width : -width) * fabsf(y));
    }
}

/* The movie and interface passes build centered orthographic projections
 * at 801B0D54 and 801C712C. Keep the original canvas proportional. */
void mmnt_ortho(DrNativeCpu *cpu) {
    const float ratio = dr_native_ui_view_pixel_aspect(640, 480);
    if (!(ratio > 1.f)) return;
    const double left = cpu->fpr[3].lane[0], right = cpu->fpr[4].lane[0];
    const float margin = (float)((right - left) * 0.5 * (ratio - 1.f));
    cpu->fpr[3].lane[0] = (float)(left - margin);
    cpu->fpr[4].lane[0] = (float)(right + margin);
}

/* Both 2D passes submit layers in ascending order, with the index in r31.
 * Layers 5-9 hold the battle HUD but are reused in menus. Check the queued
 * HP/MP frame in layer 7 before its command list is consumed and reset. */
static bool battle;
static unsigned hud_layer;

static float chip_shift(float margin) {
    return fminf(margin, 65.f);
}

static bool has_bars(DrNativeCpu *cpu, u8 *mem) {
    const u32 layer = read32(cpu, mem, 0x804c29f4u + 7 * 4);
    const u32 list = read32(cpu, mem, layer + 0x44);
    const u32 base = read32(cpu, mem, list + 0x10);
    const u32 end = read32(cpu, mem, list + 0x14);
    /* Blend, scissor and position precede the source rectangle at +32.
     * The frame is 42 x 122 at (432, 0) in the interface atlas. */
    return end >= base + 40 && read32(cpu, mem, base + 32) == (432u << 16)
        && read32(cpu, mem, base + 36) == ((42u << 16) | 122u);
}

u32 mmnt_layer(DrNativeCpu *cpu, u8 *mem) {
    const unsigned layer = cpu->nonvolatile_gpr[31 - 14];
    const float ratio = dr_native_ui_view_pixel_aspect(640, 480);
    if (layer == 5) battle = ratio > 1.f && has_bars(cpu, mem);
    hud_layer = battle && layer >= 5 && layer <= 9 ? layer : 0;
    /* Cancel the centered projection only for the screen fade pass. */
    return dr_native_ui_view_begin(cpu, layer == 15 && ratio > 1.f ? 1.f / ratio : 1.f, 0.f);
}

/* Adjust the decoded draw cursor, leaving the queued commands and game
 * coordinates intact. Text, icons, counters and fills share this cursor. */
void mmnt_position(DrNativeCpu *cpu, u8 *mem, u32 xy) {
    if (!hud_layer) return;
    const float margin = 320.f * (dr_native_ui_view_pixel_aspect(640, 480) - 1.f);
    if (!(margin > 0.f)) return;
    const float x = scalar(cpu, mem, xy), y = scalar(cpu, mem, xy + 4);
    float shift;
    if (y >= 400.f && y < 460.f && x >= 15.f && x < 550.f) {
        /* Folder, then chip details (220..550, center 385). */
        shift = x < 220.f ? margin : chip_shift(margin);
    } else if (y >= 30.f && y < 250.f && x >= 0.f && x < 160.f) {
        shift = margin;
    } else if (y >= 38.f && y <= 52.f && x >= 160.f && x < 522.f) {
        /* Custom gauge (160..522, center 341). Cap both corrections at
         * the available margin so the original gaps never shrink. */
        shift = fminf(margin, 21.f);
    } else return;
    store(cpu, mem, xy, x - shift);
}

/* The chip name has its own clipping rectangle. Scissors are expressed
 * in framebuffer coordinates, outside the orthographic projection. Map
 * both edges back to that space and round outwards to keep whole glyphs. */
void mmnt_clip(DrNativeCpu *cpu, u8 *mem) {
    if (hud_layer != 8) return;
    const u32 rect = cpu->gpr[3];
    const float x = scalar(cpu, mem, rect), y = scalar(cpu, mem, rect + 4);
    if (x != 252.f || y != 424.f) return;
    const float ratio = dr_native_ui_view_pixel_aspect(640, 480);
    if (!(ratio > 1.f)) return;
    const float margin = 320.f * (ratio - 1.f);
    const float start = x + margin - chip_shift(margin);
    const float left = floorf(start / ratio);
    const float right = ceilf((start + scalar(cpu, mem, rect + 8)) / ratio);
    store(cpu, mem, rect, left);
    store(cpu, mem, rect + 8, right - left);
}
