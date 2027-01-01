#ifndef _GAME_A2D_ITEMMGR_H_
#define _GAME_A2D_ITEMMGR_H_

/*
 * ItemMgr : Singleton<ItemMgr> (RTTI; vtable __vt__7ItemMgr; ctor ItemMgr::ItemMgr = __ct__7ItemMgrFP6ArcHdrPC8RaceInfo, dtor __dt__7ItemMgrFv).
 * Split out of game/a2d_base.h (which still includes it) so that a unit can take the manager without the rest
 * of the a2d base classes. Its users reach it as __dynamic_cast(Singleton<ItemMgr>::instance, 0, <ItemMgr RTTI>, ..).
 */

#include "types.h"
#include "game/a2d_sound.h"
#include "game/a2d_mgrobjlist.h"
#include "game/singleton.h"
#include "msl/bitset_t.h"
#include "game/a2d_objlist.h"

struct ArcHdr;          /* game/fl_dvd.h */

struct RaceInfo;

/* ItemMgr : Singleton<ItemMgr> (vtable __vt__7ItemMgr; ctor ItemMgr::ItemMgr = __ct__7ItemMgrFP6ArcHdrPC8RaceInfo, dtor __dt__7ItemMgrFv) */
/* C++: the Singleton<ItemMgr> base (game/singleton.h) gives the vtable word; its SingletonVtable / SingletonInstance
 * overloads are supplied by the ctor's unit (other units declare the instance word in their own forms) */
struct ItemMgr : Singleton<ItemMgr> {
    const struct RaceInfo* course_info; /* ctor argument: KirbyMgr's RaceInfo (game/a2d_raceinfo.h; mode, course, itemKind and the
                                     * piyorinOn / dareyanenOn / lanternOn switches read) */
    u32 randSeed;           /* ctor: common.randSeed[course] when info+0x38 == 1 (time attack), else 0; the spawn
                             * (TopRideItem_SpawnTimed) points HSD_RandSeedPtr at it while it rolls in that mode */
    struct SceneDesc* archive_root;   /* the item archive's scene_data (the ctor: FL_LoadSceneData) */
    struct Item;
    typedef ObjList<Item, 80> List;
    List list;              /* 0x10 the items on the course */
    std::bitset<22> enabledKinds;
    f32 probScale;          /* spawn-rate scale: the spawn (TopRideItem_SpawnTimed) multiplies the place's rate by it;
                             * the race mode (Update__14GameModeNormalFv) sets it from common.progressCurve, in mode 1
                             * from common.courseOptionTA, the debug menu row 確率スケール値 ("probability scale value",
                             * WidgetAllItemFolder probScale) edits it */
    u16 onCourse[22];       /* per item kind: the items out on the course (the spawns count up, the update counts the
                             * dead ones down, ItemMgr_Update); the spawn rolls only kinds below their ItemInfoHead
                             * scale[5], "max on course at once"; cleared by the ctor */
    u32 drawFrame;          /* ctor 0; ItemMgr_Draw counts its calls; ItemMgr::Item::Draw shows an item whose life is
                             * below 0x78 only on odd counts (the expiry blink) */
    SoundHandle sound;      /* 0x5C (dtor: A2D_DT_SOUNDHANDLE) */
    struct Item;            /* ItemMgr::Item (game/a2d_effector.h) */
    struct Absorber;        /* ItemMgr::Absorber (game/a2d_effector.h) */
    ItemMgr(ArcHdr* arc, const struct RaceInfo* info);
};                          /* 0x98 */

#endif
