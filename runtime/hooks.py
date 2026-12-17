# SPDX-License-Identifier: MIT
"""GREE08 revision 0 camera and artwork projection hooks."""
from native_hook_codegen import wrap_bodies


def after_dol(output, profile, options):
    wrap_bodies(output, {
        "0x801D9194": ("    extern void mmnt_camera(DrNativeCpu*, u8*);\n"
                       "    mmnt_camera(cpu, mem);", ""),
        "0x802E2934": ("    extern void mmnt_ortho(DrNativeCpu*);\n"
                       "    mmnt_ortho(cpu);", ""),
        "0x801C74A4": ("    extern u32 mmnt_layer(DrNativeCpu*, u8*);\n"
                       "    extern void dr_native_ui_view_end(DrNativeCpu*, u32);\n"
                       "    const u32 view = mmnt_layer(cpu, mem);",
                       "dr_native_ui_view_end(cpu, view);"),
        "0x801C5520": ("    extern void mmnt_position(DrNativeCpu*, u8*, u32);\n"
                       "    const u32 xy = cpu->gpr[4];",
                       "mmnt_position(cpu, mem, xy);"),
        "0x801C6D38": ("    extern void mmnt_clip(DrNativeCpu*, u8*);\n"
                       "    mmnt_clip(cpu, mem);", ""),
    })
