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
