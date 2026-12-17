# SPDX-License-Identifier: MIT
"""GREE08 revision 0 camera and artwork projection hooks."""
from native_hook_codegen import wrap_bodies


def after_dol(output, profile, options):
    wrap_bodies(output, {
        "0x801D9194": ("    extern void mmnt_camera(DrNativeCpu*, u8*);\n"
                       "    mmnt_camera(cpu, mem);", ""),
        "0x802E2934": ("    extern void mmnt_ortho(DrNativeCpu*);\n"
                       "    mmnt_ortho(cpu);", ""),
    })
