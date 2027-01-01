#ifndef GAME_VCKIND_H
#define GAME_VCKIND_H

/*
 * Machine (vehicle) kinds, the index the vc code passes around as `kind`.
 * order checked against the per-kind archive table in .data (VcStarNormal, VcStarLight, VcStarWing,
 * VcStarDevil, VcStarHydra, VcStarHeavy, VcStarSlick, VcStarFormula, VcStarDragoon, VcStarWagon,
 * VcStarRocket, VcStarRuins, VcStarTurbo, VcStarJet, VcStarFlight, VcStarFree, VcStarHandle, then the
 * VcWheel* files) and against the code: kinds below VCKIND_WHEELNORMAL (0x13) are air-ride stars,
 * the rest wheels (vcSplitKind, vcPreloadStageArchives loops to
 * VCKIND_NUM = 0x1A). The words are those of the game's own
 * label table in DbCommon.dat (Star_Normal, Star_Light .. Wheel_Scooter), the same as in the archive names.
 */
typedef enum VcKind {
    VCKIND_NORMAL,         /* VcStarNormal */
    VCKIND_LIGHT,          /* VcStarLight */
    VCKIND_WING,           /* VcStarWing */
    VCKIND_DEVIL,          /* VcStarDevil */
    VCKIND_HYDRA,
    VCKIND_HEAVY,          /* VcStarHeavy */
    VCKIND_SLICK,
    VCKIND_FORMULA,
    VCKIND_DRAGOON,
    VCKIND_WAGON,
    VCKIND_ROCKET,
    VCKIND_RUINS,          /* VcStarRuins */
    VCKIND_TURBO,
    VCKIND_JET,
    VCKIND_FLIGHT,
    VCKIND_FREE,
    VCKIND_HANDLE,         /* VcStarHandle */
    VCKIND_WINGKIRBY,
    VCKIND_WINGMETAKNIGHT,
    VCKIND_WHEELNORMAL,    /* 0x13: first wheel kind */
    VCKIND_WHEELKIRBY,
    VCKIND_WHEELWHEELIE,
    VCKIND_WHEELREX,
    VCKIND_WHEELSCOOTER,
    VCKIND_WHEELDEDEDE,
    VCKIND_WHEELVSDEDEDE,
    VCKIND_NUM             /* 0x1A */
} VcKind;

/* the two machine families; a kind is (family, index within the family) */
#define VCKIND_STAR_NUM VCKIND_WHEELNORMAL

#endif
