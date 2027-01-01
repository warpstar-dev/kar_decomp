# Kirby Air Ride

Decompilation of Kirby Air Ride (USA, `GKYE01`). The source builds a `main.dol`
identical to the original (SHA-1 `977533bb96e6a16e127946396489be1b4164ac42`).

No game data is included. You need your own copy of the game.

## Building

Requirements: Python 3 and [ninja](https://ninja-build.org). The compilers and
other tools are downloaded on the first run.

1. Copy your disc image (ISO, GCM, RVZ, ...) into `orig/GKYE01/`.
2. Run `python3 configure.py`.
3. Run `ninja`.

The build ends with `build/GKYE01/main.dol: OK` when the result matches.

## Credits

- [UnclePunch](https://github.com/UnclePunch/hoshi) (hoshi): symbol map and game structures
- [wowjinxy](https://github.com/wowjinxy/KAR): function names
- [doldecomp/kar](https://github.com/doldecomp/kar): the earlier Kirby Air Ride decompilation
- [DeDeDeK](https://github.com/DeDeDeK/karchipelago-mod), [EternalllZM](https://github.com/EternalllZM/rtd-kar): field meanings and game documentation
- [doldecomp/melee](https://github.com/doldecomp/melee): the HSD library and naming conventions
- [pikmin](https://github.com/projectPiki/pikmin), [pikmin2](https://github.com/projectPiki/pikmin2), [ac-decomp](https://github.com/ACreTeam/ac-decomp), [prime](https://github.com/PrimeDecomp/prime), [tp](https://github.com/zeldaret/tp), [tww](https://github.com/zeldaret/tww), [mkdd](https://github.com/doldecomp/mkdd), [marioparty4](https://github.com/mariopartyrd/marioparty4), [smstrikers-decomp](https://github.com/yannicksuter/smstrikers-decomp): SDK and runtime libraries
- [Cuyler36](https://github.com/Cuyler36/dolsocketlibrary): network library
- [encounter](https://github.com/encounter/decomp-toolkit): decomp-toolkit, dtk-template and objdiff

## Contact

warpstar-dev@proton.me
