#ifndef _GAME_A2D_TUNINGDB_H_
#define _GAME_A2D_TUNINGDB_H_

/*
 * TuningDB : Singleton<TuningDB> (RTTI; vtable __vt__8TuningDB 804C04E0, Singleton<TuningDB>::__vt 804C04D4;
 * ctor __ct__8TuningDBFl): the tuning value table the debug menus edit, saved to and loaded from the
 * memory card by TuningDB_Save / TuningDB_Load inside an FL_Card session (game/fl_card.h). Layout from the ctor's
 * member inits and the save / load walks; members named only where the code says what they are. C++ only.
 */

#include "msl/string.h"
#include "types.h"

/* the memory card icon set of a save (TuningDB.icons): SaveIcons_ctor starts it with one icon, SaveIcons_AddIcon adds one,
 * SaveIcons_Write writes the images to the head of the save buffer and sets the CARDStat's banner / icon fields,
 * SaveIcons_GetSize gives the size they take there */
typedef struct SaveIcons {
    const void* banner;         /* 0x00 */
    const void* bannerTlut;     /* 0x04 */
    const void* icon[8];        /* 0x08 */
    const void* iconTlut[8];    /* 0x28 */
    u8 speed[8];                /* 0x48 CARDSetIconSpeed */
    u8 numIcons;                /* 0x50 */
    u8 anim;                    /* 0x51 */
} SaveIcons;                    /* 0x54 */

struct CARDStat;
extern "C" {
void SaveIcons_ctor(SaveIcons* self, u8 speed, const void* icon, const void* iconTlut);
void SaveIcons_AddIcon(SaveIcons* self, u8 speed, const void* icon, const void* iconTlut);
s32 SaveIcons_Write(SaveIcons* src, u8* buf, struct CARDStat* stat);
s32 SaveIcons_GetSize(SaveIcons* self);
}

#include "game/singleton.h"
#include "game/kar_list.h"

#include "msl/tree_t.h"
#include "msl/list_t.h"

struct TuningDB : Singleton<TuningDB> {
    /* one registered value (TuningDB_Save writes size then the data bytes, TuningDB_Load copies them back, min(saved, size),
     * and reports a size mismatch) */
    struct Data {
        Data(void* d, u32 n) : data(d), size(n) {}
        Data(const Data& o) : data(o.data), size(o.size) {}

        void* data;
        u32 size;
    };
    /* the values registered under a name; load set: TuningDB_Load copies the saved values in */
    struct Values {
        Values();

        std::list<Data> list;
        u8 load;
    };
    struct Less {
        Less() {}
        bool operator()(const char* a, const char* b) const { return strcmp(a, b) < 0; }

        u8 x;
    };

    TuningDB(s32 chan);
    ~TuningDB() {}
    void add(char* key, void* p, u32 n) { map[key].list.push_back(Data(p, n)); }

    std::map<char*, Values, Less> map;    /* 0x04 */
    SaveIcons icons;        /* 0x14 the card icon set (three 0x400-byte images over one 0x200-byte palette) */
    s32 chan;               /* 0x68 the ctor's argument: the memory card slot */
};
/* outside the class: the list members follow the map's in the object */
inline TuningDB::Values::Values() : load(1) {}
extern "C" s32 TuningDB_Load(TuningDB* self, char* name);
/* its dtor (a2d_gamemodetuning.cpp; the TuningDB vtable lists it) */


extern "C" {
s32 TuningDB_Save(TuningDB* self, char* name);
}

#endif
