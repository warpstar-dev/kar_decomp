#!/usr/bin/env python3

###
# Generates build files for the project.
# This file also includes the project configuration,
# such as compiler flags and the object matching status.
#
# Usage:
#   python3 configure.py
#   ninja
#
# Append --help to see available options.
###

import argparse
import sys
from pathlib import Path
from typing import Any, Dict, List

from tools.project import (
    Object,
    ProgressCategory,
    ProjectConfig,
    calculate_progress,
    generate_build,
    is_windows,
)

# Game versions
DEFAULT_VERSION = 0
VERSIONS = [
    "GKYE01",  # 0 - Kirby Air Ride (USA)
]

parser = argparse.ArgumentParser()
parser.add_argument(
    "mode",
    choices=["configure", "progress"],
    default="configure",
    help="script mode (default: configure)",
    nargs="?",
)
parser.add_argument(
    "-v",
    "--version",
    choices=VERSIONS,
    type=str.upper,
    default=VERSIONS[DEFAULT_VERSION],
    help="version to build",
)
parser.add_argument(
    "--build-dir",
    metavar="DIR",
    type=Path,
    default=Path("build"),
    help="base build directory (default: build)",
)
parser.add_argument(
    "--binutils",
    metavar="BINARY",
    type=Path,
    help="path to binutils (optional)",
)
parser.add_argument(
    "--compilers",
    metavar="DIR",
    type=Path,
    help="path to compilers (optional)",
)
parser.add_argument(
    "--map",
    action="store_true",
    help="generate map file(s)",
)
parser.add_argument(
    "--debug",
    action="store_true",
    help="build with debug info (non-matching)",
)
if not is_windows():
    parser.add_argument(
        "--wrapper",
        metavar="BINARY",
        type=Path,
        help="path to wibo or wine (optional)",
    )
parser.add_argument(
    "--dtk",
    metavar="BINARY | DIR",
    type=Path,
    help="path to decomp-toolkit binary or source (optional)",
)
parser.add_argument(
    "--objdiff",
    metavar="BINARY | DIR",
    type=Path,
    help="path to objdiff-cli binary or source (optional)",
)
parser.add_argument(
    "--sjiswrap",
    metavar="EXE",
    type=Path,
    help="path to sjiswrap.exe (optional)",
)
parser.add_argument(
    "--ninja",
    metavar="BINARY",
    type=Path,
    help="path to ninja binary (optional)",
)
parser.add_argument(
    "--verbose",
    action="store_true",
    help="print verbose output",
)
parser.add_argument(
    "--non-matching",
    dest="non_matching",
    action="store_true",
    help="builds equivalent (but non-matching) or modded objects",
)
parser.add_argument(
    "--warn",
    dest="warn",
    type=str,
    choices=["all", "off", "error"],
    help="how to handle warnings",
)
parser.add_argument(
    "--no-progress",
    dest="progress",
    action="store_false",
    help="disable progress calculation",
)
args = parser.parse_args()

config = ProjectConfig()
config.version = str(args.version)
version_num = VERSIONS.index(config.version)

# Apply arguments
config.build_dir = args.build_dir
config.dtk_path = args.dtk
config.objdiff_path = args.objdiff
config.binutils_path = args.binutils
config.compilers_path = args.compilers
config.generate_map = args.map
config.non_matching = args.non_matching
config.sjiswrap_path = args.sjiswrap
config.ninja_path = args.ninja
config.progress = args.progress
if not is_windows():
    config.wrapper = args.wrapper
# Don't build asm unless we're --non-matching
if not config.non_matching:
    config.asm_dir = None

# Tool versions
config.binutils_tag = "2.42-2"
config.compilers_tag = "20251118"
config.dtk_tag = "v1.8.3"
config.objdiff_tag = "v3.6.1"
config.sjiswrap_tag = "v1.2.2"
config.wibo_tag = "1.0.3"

# Project
config.config_path = Path("config") / config.version / "config.yml"
config.check_sha_path = Path("config") / config.version / "build.sha1"
config.asflags = [
    "-mgekko",
    "--strip-local-absolute",
    "-I include",
    f"-I build/{config.version}/include",
    f"--defsym BUILD_VERSION={version_num}",
]
config.ldflags = [
    "-fp hardware",
    "-nodefaults",
]
if args.debug:
    config.ldflags.append("-g")  # Or -gdwarf-2 for Wii linkers
if args.map:
    config.ldflags.append("-mapunused")
    # config.ldflags.append("-listclosure") # For Wii linkers

# Use for any additional files that should cause a re-configure when modified
config.reconfig_deps = []

# Optional numeric ID for decomp.me preset
# Can be overridden in libraries or objects
config.scratch_preset_id = None

# Base flags, common to most GC/Wii games.
# Generally leave untouched, with overrides added below.
cflags_base = [
    "-nodefaults",
    "-proc gekko",
    "-align powerpc",
    "-enum int",
    "-fp hardware",
    "-Cpp_exceptions off",
    "-O4,p",
    "-inline auto",
    '-pragma "cats off"',
    '-pragma "warn_notinlined off"',
    "-maxerrors 1",
    "-nosyspath",
    "-RTTI off",
    "-fp_contract on",
    "-str reuse",
    "-sdata 8",  # target .data holds 0x1C-byte strings, so not 32
    "-multibyte",  # For Wii compilers, replace with `-enc SJIS`
    "-i include",
    f"-i build/{config.version}/include",
    f"-DBUILD_VERSION={version_num}",
    f"-DVERSION_{config.version}",
]

# Debug flags
if args.debug:
    # Or -sym dwarf-2 for Wii compilers
    cflags_base.extend(["-sym on", "-DDEBUG=1"])
else:
    cflags_base.append("-DNDEBUG=1")

# Warning flags
if args.warn == "all":
    cflags_base.append("-W all")
elif args.warn == "off":
    cflags_base.append("-W off")
elif args.warn == "error":
    cflags_base.append("-W error")

# Metrowerks library flags
cflags_runtime = [
    *cflags_base,
    "-use_lmw_stmw on",
    "-str reuse,pool,readonly",
    "-gccinc",
    "-common off",
    "-inline auto",
]

# REL flags
cflags_rel = [
    *cflags_base,
    "-sdata 0",
    "-sdata2 0",
]

config.linker_version = "GC/1.3.2"


# Helper function for Dolphin libraries
def DolphinLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.2.5n",
        "cflags": cflags_base,
        "progress_category": "sdk",
        "objects": objects,
    }


# Helper function for game code
def GameLib(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        # Game code matches GC/2.6 (a superset of what 1.3.2 matches); library
        # units pin their own compiler in units.txt.
        "mw_version": "GC/2.6",
        "cflags": cflags_base,
        "progress_category": "game",
        "objects": objects,
    }


# Helper function for REL script objects
def Rel(lib_name: str, objects: List[Object]) -> Dict[str, Any]:
    return {
        "lib": lib_name,
        "mw_version": "GC/1.3.2",
        "cflags": cflags_rel,
        "progress_category": "game",
        "objects": objects,
    }


Matching = True                   # Object matches and should be linked
NonMatching = False               # Object does not match and should not be linked
Equivalent = config.non_matching  # Object should be linked when configured with --non-matching


# Object is only matching for specific versions
def MatchingFor(*versions):
    return config.version in versions


config.warn_missing_config = True
config.warn_missing_source = False

# Registered translation units live in config/GKYE01/units.txt, one per line:
#   <Matching|NonMatching> <source path> [mw_version=GC/x.y] [cflags=<preset>]
# Keep a unit NonMatching until tools/check.py reports 100%, then flip to Matching.
# Dolphin SDK network libraries (src/lib/net): eth/ethsec/md5/base64 use the
# MKDD dolphin flags, the IP socket stack uses dolsocketlibrary's flags.
# Both build against the vendored headers in src/lib/net/include.
cflags_net_includes = [
    "-i src/lib/net/include",
    "-i src/lib/net/include/libc",
    "-prefix kar_net.h",  # KAR names (fn_*) for SDK/MSL callees
]
cflags_eth = [
    "-nodefaults", "-proc gekko", "-align powerpc", "-enum int", "-fp hardware",
    "-Cpp_exceptions off", "-inline auto", '-pragma "cats off"',
    '-pragma "warn_notinlined off"', "-use_lmw_stmw on", "-maxerrors 1",
    "-nosyspath", "-RTTI off", "-multibyte", "-fp fmadd", "-fp_contract off",
    "-char signed", "-str reuse", "-common off", "-O4,p", "-w off",
    *cflags_net_includes,
]
cflags_dsock = [
    "-nodefaults", "-proc gekko", "-fp hard", "-char signed", "-Cpp_exceptions off",
    "-enum int", '-pragma "cats off"', "-O4,p", "-inline auto", "-maxerrors 1",
    "-nosyspath", "-w off",
    *cflags_net_includes,
]

cflags_sdk = [*cflags_base, "-fp_contract off"]

cflags_presets = {
    "base": cflags_base,
    # Dolphin SDK libraries: no fused multiply-add (pikmin2, tp, tww). EXIBios.c is also built without scheduling
    # (tp / tww: other flags for this file alone), GXInit.c without the peephole pass (tp, tww, smstrikers: "-opt nopeephole")
    "sdk": cflags_sdk,
    "sdk_nosched": [*cflags_sdk, "-schedule off"],
    "sdk_nopeep": [*cflags_sdk, "-opt nopeephole"],
    # gcpmemcard.c: no function is inlined that its source does not call inline (a 48-byte function stays a call next to
    # its caller). dbmapcoll.c: six calls of three small functions defined ahead of their callers stay calls
    "noauto": [*cflags_base, "-inline noauto"],
    "runtime": cflags_runtime,
    # c272: MSL and MetroTRK were built with deferred inlining (pikmin2 MSL_C Makefile, mp4 cflags_msl/cflags_trk):
    # mwcc then emits a TU's functions in reverse source order and inlines callees that are defined later
    "msl": [*cflags_runtime, "-inline auto,deferred"],
    "trk": [*cflags_base, "-use_lmw_stmw on", "-str reuse,readonly", "-sdata 0", "-sdata2 0", "-inline auto,deferred"],
    # serpoll.c and the two EXI2 driver mains keep the default small-data limit (pikmin2, smstrikers: "-sdata 8"):
    # their 4-byte objects are in .sbss
    "trk_sdata": [*cflags_base, "-use_lmw_stmw on", "-str reuse,readonly", "-inline auto,deferred"],
    # libraries built without small data (HVQM4 decoder): statics go to .bss
    "nosdata": [*cflags_base, "-sdata 0", "-sdata2 0"],
    # Gecko_ExceptionPPC.cp: C++ with exceptions and RTTI, deferred inlining, strings not pooled (pikmin2 configure.py)
    "exception": [*cflags_base, "-use_lmw_stmw on", "-str reuse,readonly", "-gccinc", "-common off",
                  "-inline auto,deferred", "-RTTI on", "-Cpp_exceptions on"],
    # C++ files. const_strings off: string literals are char[], as under `#pragma cplusplus on` (some headers still hand them to char* / void*)
    "cxx": [*cflags_base, "-RTTI on", "-lang=c++", '-pragma "const_strings off"'],
    "runtime_cxx": [*cflags_runtime, "-lang=c++", '-pragma "const_strings off"'],
    "eth": cflags_eth,
    "dsock": cflags_dsock,
}

# Flags of single units on top of their preset (units.txt: extra_cflags=<name>)
extra_cflags_presets = {
    # GCN_mem_alloc.c: string literals in .rodata, not pooled (tp and tww give this file the same flags)
    "readonly_strings": ["-str reuse,nopool,readonly"],
}


def load_units(path: str) -> List[Object]:
    objects = []
    with open(path, encoding="utf-8") as f:
        for line in f:
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            status, name, *opts = line.split()
            kwargs: Dict[str, Any] = {}
            for opt in opts:
                key, value = opt.split("=", 1)
                if key == "cflags":
                    kwargs["cflags"] = cflags_presets[value]
                elif key == "extra_cflags":
                    kwargs[key] = extra_cflags_presets[value]
                elif key == "extab_padding":
                    # Hex padding bytes mwcc left uninitialised in a CatchBlock
                    # record; dtk's `extab clean` rewrites them (project.py
                    # formats the list back to hex for the command).
                    kwargs[key] = list(bytes.fromhex(value))
                else:
                    kwargs[key] = value
            objects.append(Object(status == "Matching", name, **kwargs))
    return objects


config.libs = [
    GameLib("game", load_units("config/GKYE01/units.txt")),
]


# Optional callback to adjust link order. This can be used to add, remove, or reorder objects.
# This is called once per module, with the module ID and the current link order.
#
# For example, this adds "dummy.c" to the end of the DOL link order if configured with --non-matching.
# "dummy.c" *must* be configured as a Matching (or Equivalent) object in order to be linked.
def link_order_callback(module_id: int, objects: List[str]) -> List[str]:
    # Don't modify the link order for matching builds
    if not config.non_matching:
        return objects
    if module_id == 0:  # DOL
        return objects + ["dummy.c"]
    return objects


# Uncomment to enable the link order callback.
# config.link_order_callback = link_order_callback


# Optional extra categories for progress tracking
# Adjust as desired for your project
config.progress_categories = [
    ProgressCategory("game", "Game Code"),
    ProgressCategory("sdk", "SDK Code"),
]
config.progress_each_module = args.verbose
# Optional extra arguments to `objdiff-cli report generate`
config.progress_report_args = [
    # Marks relocations as mismatching if the target value is different
    # Default is "functionRelocDiffs=none", which is most lenient
    # "--config functionRelocDiffs=data_value",
]

if args.mode == "configure":
    # Write build.ninja and objdiff.json
    generate_build(config)
elif args.mode == "progress":
    # Print progress information
    calculate_progress(config)
else:
    sys.exit("Unknown mode: " + args.mode)
