#ifndef _GAME_A2D_BG8000_H_
#define _GAME_A2D_BG8000_H_

/*
 * The BG8000 course's breakable poles (柱, "HASHIRA" parts; BG8000_PrintInfo's pillar* rows, game/a2d_bginfo.h).
 *
 * BG8000::Pole : Course::GimmickHandle (__vt__Q26BG80004Pole 804E8F00, 2 slots: dtor __dt__Q26BG80004PoleFv
 *   BG8000::Pole::~Pole, 80344AB8; 0x10C: __ct__Q26BG800013PoleContainerFUcP7FL_JObjP7FL_JObj allocates it, ctor BG8000::Pole::Pole): one pole, held in
 *   BG8000::poles. Update__Q26BG80004PoleFv runs its states, Break__Q26BG80004PoleFv breaks it (Touch__Q26BG80004PoleFP9WallQuery
 *   calls it when a rider hits the pole faster than pillarBreakSpeed): the four child joints of `breakjobj_` fly off
 *   from piecePos with pieceVel (gravity 0.05 per frame) while the EffectHandle shows effect 0x2A35.
 */

#include "types.h"
#include "dolphin/mtxtypes.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "game/a2d_effect.h"
#include "game/a2d_sound.h"

struct DynamicModelDesc; /* sctypes.h */

#include "game/a2d_base.h"
#include "game/a2d_coursepolicy.h"
#include "game/a2d_grindrail.h"
#include "msl/vector_t.h"
extern "C" void HSD_JObjUnref(struct HSD_JObj* jobj);

/* BG8000 (the space course; RTTI, __vt__6BG8000) : Course::ControlPolicy. The ctor publishes the object in BG8000_instance (the dtor
 * clears it). */
class BG8000 : public Course_ControlPolicy {
public:
    struct Pole : Course::GimmickHandle {
        Pole(HSD_JObj* jobj, HSD_JObj* hidejobj, struct FL_JObj* breakModel, s32 kind, char* wallName);
        virtual ~Pole() { HSD_JObjUnref(breakjobj_); }
        virtual void slot1() {}
        void Reset();           /* back to the wait state */
        void EnterWait();       /* state 0 */
        void Break();           /* state 4: the pieces fly off */
        void Update();
        void Draw();
        void Touch(WallQuery* q);       /* breaks it when the query is a fast enough rider's */
        HSD_JObj* joint;        /* 0x04 ctor arg 1: the model joint PoleContainer's ctor found by name (FL_JObj_FindJoint);
                                 * the FL_JObj animation calls run under it */
        HSD_JObj* hideJObj;     /* 0x08 ctor arg 2: the "*HASHIRA_MODEL_<row><n>*" joint PoleContainer's ctor finds beside
                                 * `joint` (assert "hidejobj") */
        HSD_JObj* breakjobj_;         /* 0x0C HSD_JObjLoadJoint of the pole desc's joint; its children are the pieces */
        struct DynamicModelDesc* breakmodelset_; /* 0x10 the pole desc's model set (assert "breakmodelset_"): its joint is loaded into breakjobj_ */
        s32 var_hashiraKind;    /* 0x14 ctor arg 4: 0 for the "*HASHIRA_A?*" poles, 1 for the "*HASHIRA_B?*" ones */
        s32 state;              /* 0x18 Update__Q26BG80004PoleFv: 0 wait, 1 / 2 the FL_JObj animation ranges 6..60 / 61..90, 3 up,
                                 * 4 broken, 5 wait before state 0; Touch__Q26BG80004PoleFP9WallQuery breaks it in states 2 / 3 */
        u32 timer;              /* 0x1C frames left in states 0 / 4 / 5 (state 0: pillarAvgWait * HSD_Randf() + 1) */
        char* wallName;         /* 0x20 ctor arg 5: FL_JObj_FindDObjNameUnder(model, joint, "*WALL_HASHIRA*"), the pole's wall part name;
                                 * Touch__Q26BG80004PoleFP9WallQuery glob-matches the wall query's part name against it */
        Vec3 piecePos[4];       /* 0x24 the pieces' offsets (zeroed when it breaks) */
        Vec3 pieceVel[4];       /* 0x54 their velocities */
        EffectHandle effect;    /* 0x84 */
        SoundHandle sound;      /* 0xD0 */
    };              /* 0x10C */

    BG8000();
    virtual void Update();                      /* 1: declared ahead of the dtor */
    virtual void Draw();                        /* 2 */
    virtual void OnWallHit(WallQuery* q);       /* 6 */
    virtual void OnGroundHit(GroundQuery* q);   /* 7 */
    virtual void Reset();                       /* 9 */
    virtual ~BG8000();

    struct PoleContainer {
        PoleContainer(u8 on, struct FL_JObj* model, struct FL_JObj* breakTop);
        virtual ~PoleContainer()
        {
            for (u32 i = 0; i < poles.size; i++) {
                delete poles.data[i];
            }
        }
        /* every pole back to its wait state, the per-player break counts cleared */
        virtual void Reset()
        {
            for (u32 i = 0; i < poles.size; i++) {
                poles.data[i]->Reset();
            }
            breakCount[0] = 0;
            breakCount[1] = 0;
            breakCount[2] = 0;
            breakCount[3] = 0;
        }
        virtual void Update()
        {
            if (active) {
                for (u32 i = 0; i < poles.size; i++) {
                    poles.data[i]->Update();
                }
            }
        }
        virtual void Draw()
        {
            if (active) {
                for (u32 i = 0; i < poles.size; i++) {
                    poles.data[i]->Draw();
                }
            }
        }
        Vector<Pole*> poles;           /* 0x04 */
        u8 active;                  /* 0x10 the ctor's first argument, the course's IsYakumonoOn() */
        u32 breakCount[4];          /* 0x14 poles broken per player (Touch__Q26BG80004PoleFP9WallQuery counts up at the rider's GetPlayer(),
                                     * saturating) */
    };                              /* 0x24 */

    HSD_JObj* spaceJObj_;                        /* 0x04 the course model's "*SPACE*" joint (FL_JObj_FindJoint; assert
                                                 * "spaceJObj_") */
    f32 spaceAnimRate;                          /* 0x08 BG8000Info spaceAnimRate, set on all of spaceJObj_'s AObjs */
    EffectHandle effect;                        /* 0x0C */
    GrindRailContainer grind;                   /* 0x58 */
    PoleContainer poles;                        /* 0x100 */
};

typedef BG8000::Pole BG8000_Pole;

extern "C" BG8000* BG8000_instance;     /* set by the ctor, cleared by the dtor */

#endif
