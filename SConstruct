#!/usr/bin/env python
"""Build script for the GAS GDExtension.

Usage (Windows / MinGW):
    scons platform=windows use_mingw=yes target=template_debug arch=x86_64 -j8
    scons platform=windows use_mingw=yes target=template_release arch=x86_64 -j8

On Linux/macOS, omit `use_mingw=yes` and pick the matching platform.
"""

import os
import sys

env = SConscript("thirdparty/godot-cpp/SConstruct", {"api_version": "4.8"})

env.Append(CPPPATH=["src/"])
sources = Glob("src/*.cpp") + Glob("src/*/*.cpp")

# Runtime binaries belong inside the drop-in addon directory.
addon_bin = "addons/gas/bin"

if env["platform"] == "macos":
    library = env.SharedLibrary(
        "{}/{}gas.{}.{}.{}.dylib".format(
            addon_bin, env["SHLIBPREFIX"], env["platform"], env["target"], env["arch"]
        ),
        source=sources,
    )
elif env["platform"] == "ios":
    suffix = ".simulator" if env["ios_simulator"] else ""
    library = env.SharedLibrary(
        "{}/libgas.{}.{}{}.a".format(addon_bin, env["platform"], env["target"], suffix),
        source=sources,
    )
else:
    library = env.SharedLibrary(
        "{}/{}gas{}{}".format(
            addon_bin, env["SHLIBPREFIX"], env["suffix"], env["SHLIBSUFFIX"]
        ),
        source=sources,
    )

env.NoCache(library)
Default(library)
