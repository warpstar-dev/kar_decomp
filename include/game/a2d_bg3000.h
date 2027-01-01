#ifndef _GAME_A2D_BG3000_H_
#define _GAME_A2D_BG3000_H_
/* BG3000 (the stage's Course::ControlPolicy, a2d_bg3000.cpp) and the classes it owns: the floating island BG3000_Ukishima, the
 * springboard bridge BG3000_Namihashi, the turning island BG3000_Mawarushima (each held by an auto_ptr), the ships and ship lines.
 * game/a2d_gamesession.cpp's clear checks read island->switchCount[me] and jumpCount[me]. C++ only. */
#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/a2d_effect.h"
#include "game/a2d_sound.h"
#include "game/a2d_base.h"
#include "game/a2d_coursepolicy.h"
#include "game/a2d_cpuobstaclehandle.h"
#include "game/kar_cpp.h"
#include "game/kar_vec.h"

/* BG3000_Ukishima: the floating island (浮島 UKISHIMA, 0x120: the ctor's operator new), BG3000::island. Switch
 * reset BG3000_Ukishima::ResetSwitch, ground touch OnGroundHit, floor push OnSegmentHit with GetBeltPush. Stepping on "GROUND_SWITCH1" toggles the island: state 0 still,
 * 2 starting, 1 moving (bobbing by islandBobPeriod / islandShakeAmp, the belts running), 3 stopping; "*JUMP_UK*"
 * launches a rider (islandJumpSpeed). */
struct BG3000_Ukishima {
    BG3000_Ukishima(u8 on);
    void Update();
    void OnGroundHit(GroundQuery* q);
    void OnSegmentHit(SegmentQuery* q);
    Vec3* GetBeltPush(s32 belt);    /* 2 "GROUND_BELT1", 3 "GROUND_BELT2"; NULL for others and at the start of the bob cycle */
    void ResetSwitch();

    HSD_JObj* jobj_;        /* 0x00 UKISHIMA (the assert expressions name the members) */
    HSD_JObj* jobjShadow_;  /* 0x04 UKIKAGE* */
    HSD_JObj* jobjJump_;    /* 0x08 UKISHIMA_JUMP_A */
    u8 padC[0x10 - 0x0C];
    HSD_JObj* switchjobj_;  /* 0x10 SWITCH* */
    HSD_JObj* belt0jobj_;   /* 0x14 UKIHASHI00* */
    HSD_JObj* belt1jobj_;   /* 0x18 UKIHASHI01* */
    Vec belt0Push;         /* 0x1C the push of "GROUND_BELT1" (belt0jobj_'s world x axis scaled by the bob and
                             * conveyorSlopeCoef, Update; GetBeltPush(2)) */
    Vec belt1Push;         /* 0x28 the same for "GROUND_BELT2" (belt1jobj_; GetBeltPush(3)) */
    s32 state;              /* 0x34 0 still, 2 starting, 1 moving, 3 stopping (the switch animation ranges) */
    f32 x38;
    u8 stopRequest;         /* 0x3C set by a switch press while moving (OnGroundHit); the update (Update) then
                             * switches state 1 -> 3 and clears it */
    u8 x3d;
    u8 yakumonoOn;          /* 0x3E ctor argument: BG3000's IsYakumonoOn() (as BG5000_River);
                             * 0 leaves the island still and ignores touches */
    u8 pad3f;
    s32 x40;
    u32 switchTimer;        /* 0x44 300 after a switch press, counted down; presses are ignored until it runs out */
    u32 bobFrame;           /* 0x48 frames into the bob cycle (phase = bobFrame * 2pi / islandBobPeriod) */
    SoundHandle beltSound;  /* 0x4C sound 0x8002A at the switch while the belts run */
    u32 beltPhase;          /* 0x88 the belt animation frame mod 100 of the last update */
    SoundHandle jumpSound;  /* 0x8C sound 0x8002B on a "*JUMP_UK*" launch */
    SoundHandle switchSound;/* 0xC8 sound 0x80001 on a switch press */
    CpuObstacleHandle cpuObstacle[3];   /* 0x104 set up when yakumonoOn */
    u32 switchCount[4];     /* 0x110 per player (KirbyHandle::GetPlayer): switch presses */
};

/* BG3000_Namihashi: the springboard bridge (NAMIHASHI, 0x11C: the ctor's operator new; BG3000Info springboard*), BG3000::springboard.
 * Riders near it
 * ("hit3", "*JUMP_NA*") weigh the board down (springboardKirbyWeight against springboardSpring / springboardWeight);
 * its "*JUMP_NA*" pads launch a rider (springboardJumpSpeed). */
struct BG3000_Namihashi {
    BG3000_Namihashi(u8 on);
    void Update();
    void OnGroundHit(GroundQuery* q);
    HSD_JObj* jobj_;        /* 0x00 NAMIHASHI*: rotate.z = -tilt */
    HSD_JObj* jobjShadow_;  /* 0x04 NAMIKAGE*: scale.x follows the tilt */
    HSD_JObj* jobjJumpA_;   /* 0x08 NAMIHASHI_JUMP_A* */
    HSD_JObj* jobjJumpB_;   /* 0x0C NAMIHASHI_JUMP_B* */
    HSD_JObj* jobjJumpC_;   /* 0x10 NAMIHASHI_JUMP_C* */
    char* nameJumpA_;       /* 0x14 the "*JUMP_NA*" part under jobjJumpA_ (FL_JObj_FindDObjNameUnder), strcmp'd with the touched part */
    char* nameJumpB_;       /* 0x18 */
    char* nameJumpC_;       /* 0x1C */
    f32 tilt;               /* 0x20 the board angle, at most 12 degrees (0.20943952) */
    f32 tiltSpeed;          /* 0x24 added to tilt each frame, damped (0.98 while shaking, else 0.84) */
    f32 tiltAccel;          /* 0x28 (rider weight - spring) / springboardWeight */
    f32 riderCount;         /* 0x2C riders on the board: rises at once, falls by 0.012 a frame (above 1: by 0.012 for each rider missing) */
    u32 shakeTimer;         /* 0x30 springboardShakeTime while riders are on, counted down */
    u32 var_leaveTimer;                     /* 0x34: 60 once riderCount has sunk to the riders left on it, counted down; no other reader */
    u8 nearGround;          /* 0x38 the toucher's height (KirbyHandle::GetGroundDist) is at most 1.0 (OnGroundHit);
                             * only then does a "*JUMP_NA*" pad launch it */
    u8 riderOn[4];          /* 0x39 per player (KirbyHandle::GetPlayer): near the board this frame (cleared by the update) */
    u8 pad3d[0x40 - 0x3D];
    Vec riderPos[4];       /* 0x40 per player: the position given when riderOn was set */
    Vec pos;               /* 0x70 jobj_'s translation (ctor) */
    SoundHandle jumpSound;  /* 0x7C sound 0x8002B on a launch */
    SoundHandle creakSound; /* 0xB8 sound 0x80029 at pos when the board swings back */
    u8 creakPlaying;        /* 0xF4 set with creakSound, cleared when its track stops */
    u8 yakumonoOn;          /* 0xF5 ctor argument: BG3000's IsYakumonoOn(); 0 leaves the board still */
    CpuObstacleHandle cpuObstacleA[3];  /* 0xF8 set up when yakumonoOn, at the "NAMIHASHI" board's ends */
    CpuObstacleHandle cpuObstacleB[3];  /* 0x104 */
    CpuObstacleHandle cpuObstacleC[3];  /* 0x110 */
};

/* BG3000_Mawarushima: the turning island (MAWARUSHIMA, 0x30: the ctor's operator new; BG3000Info spinIsland*), BG3000::spinIsland. It turns by
 * spinIslandSpeed degrees a frame (its shadows the other way); with spinIslandReverseOk it slows down, stops, and
 * turns back up the other way. */
struct BG3000_Mawarushima {
    BG3000_Mawarushima(u8 on);
    void Update();
    void OnGroundHit(GroundQuery* q);
    void OnSegmentHit(SegmentQuery* q);
    HSD_JObj* jobj_;        /* 0x00 MAWARUSHIMA* */
    HSD_JObj* jobjShadowA_; /* 0x04 MAWARUKAGE_A* */
    HSD_JObj* jobjShadowB_; /* 0x08 MAWARUKAGE_B* */
    HSD_JObj* jobjShadowC_; /* 0x0C MAWARUKAGE_C* */
    u32 startTimer;         /* 0x10 counts up to 240 frames before the island starts turning */
    u32 timer;              /* 0x14 frames in the current state */
    bool reverse;           /* 0x18 the turning direction, flipped while stopped */
    u8 yakumonoOn;          /* 0x19 ctor argument: BG3000's IsYakumonoOn(); 0 leaves it still */
    u8 pad1a[0x1C - 0x1A];
    s32 state;              /* 0x1C 0 turning (400 frames), 1 slowing (300), 2 stopped (60), 3 speeding up (300) */
    f32 turn;               /* 0x20 this frame's turn (radians) */
    CpuObstacleHandle cpuObstacleA; /* 0x24 on the "MAWARUISEKI_A*" joint */
    CpuObstacleHandle cpuObstacleB; /* 0x28 "MAWARUISEKI_B*" */
    CpuObstacleHandle cpuObstacleC; /* 0x2C "MAWARUISEKI_C*" */
};

/* BG3000_Ship: a ship ("*SHIP_A*".."*SHIP_C*", found by a2d_bg3000.h's inline joint lookup, line 0x229), BG3000::leaves.
 * Update__6BG3000Fv puts an idle ship on a free ship line (BG3000::lines) at a random speed in [speedMin, speedMax] and
 * sails it from `from` to `to`. */
struct BG3000_Ship {
    HSD_JObj* jobj;         /* 0x00 */
    Vec3* from;             /* 0x04 the line's start: its first "SLINE_*" joint's translation */
    Vec3* to;               /* 0x08 the line's end */
    s32 state;              /* 0x0C 0 idle (hidden), 1 sailing, 2 arrived */
    f32 rate;               /* 0x10 t per frame: the speed / the line's length */
    f32 t;                  /* 0x14 the way along the line, 0..1 */
    f32 speedMax;           /* 0x18 ctor 0.2 / 0.12 / 0.24 */
    f32 speedMin;           /* 0x1C ctor 0.12 / 0.1 / 0.12 */
};

/* BG3000_ShipLine: a ship line ("SLINE_AA*" -> "SLINE_AB*", "SLINE_BA*" -> "SLINE_BB*"), BG3000::lines: the ship on it */
struct BG3000_ShipLine {
    BG3000_Ship* owner;         /* 0x00 the ship sailing it, 0 free */
    Vec3* from;             /* 0x04 &shipLineX0_->translate */
    Vec3* to;               /* 0x08 &shipLineX1_->translate */
};

/* the ship lines and the ships on them */
struct BG3000_ShipLines {
    BG3000_ShipLines()
    {
        for (u32 i = 0; i < 2; i++) {
            line[i].owner = 0;
            line[i].from = 0;
            line[i].to = 0;
        }
    }
    BG3000_ShipLine* get(s32 n) { return &line[n]; }
    void release(BG3000_Ship* l)
    {
        s32 n;
        for (n = 0; n < 2; n++) {
            if (line[n].owner == l) {
                line[n].owner = 0;
                return;
            }
        }
    }
    s32 findFree(BG3000_Ship* owner)
    {
        s32 n;
        for (n = 0; n < 2; n++) {
            if (line[n].owner == 0) {
                line[n].owner = owner;
                return n;
            }
        }
        return 2;
    }
    BG3000_ShipLine line[2];
};

/* BG3000 (RTTI, __vt__6BG3000) : Course::ControlPolicy; a2d_bg3000.cpp. The ctor publishes the object in BG3000_instance (the dtor clears
 * it). */
class BG3000 : public Course_ControlPolicy {
public:
    BG3000();
    virtual void Update();                          /* 1: declared ahead of the dtor */
    virtual void Draw();                            /* 2: empty */
    virtual void OnGroundHit(GroundQuery* q);       /* 7 */
    virtual void OnSegmentHit(SegmentQuery* q);     /* 8 */
    virtual void Reset();                           /* 9 */
    virtual ~BG3000();
    void ResetCloud();      /* the clouds' animation restart */

    BG3000_Ship leaves[3];      /* 0x04 the ships */
    BG3000_ShipLines lines;     /* 0x64 the ship lines */
    kar::auto_ptr<BG3000_Ukishima> island;          /* 0x7C the floating island (BG3000Info island*: 浮島) */
    kar::auto_ptr<BG3000_Namihashi> springboard;    /* 0x80 the springboard bridge (springboard*: 跳ね板) */
    kar::auto_ptr<BG3000_Mawarushima> spinIsland;   /* 0x84 the turning island (spinIsland*: 回転島) */
    u8 pad88[0xc];
    HSD_JObj* cloud_;           /* 0x94 "KUMO*" */
    HSD_JObj* wool_;            /* 0x98 "*WATAGE*" */
    EffectHandle woolEffect;    /* 0x9C effect 0x2841 at wool_, restarted when it ends (Update) */
    HSD_JObj* shipLineA0_;
    HSD_JObj* shipLineA1_;
    HSD_JObj* shipLineB0_;
    HSD_JObj* shipLineB1_;
    u32 jumpCount[4];       /* 0xF8 per player (KirbyHandle::GetPlayer): launches off the "*JUMP_UK*" / "*JUMP_NA*" pads */
    void CountJump(u32 player)
    {
        if (jumpCount[player] < 0xFFFFFFFF) {
            jumpCount[player]++;
        }
    }
    void play(s32 id, s32 b, HSD_JObj* j)
    {
        EffectHandle_Kill(&woolEffect, 0);
        EffectHandle_Set(&woolEffect, id, b, j, 0, 0);
    }
};

extern "C" BG3000* BG3000_instance;

#endif
