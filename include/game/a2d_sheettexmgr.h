#ifndef _GAME_A2D_SHEETTEXMGR_H_
#define _GAME_A2D_SHEETTEXMGR_H_

/*
 * SheetTexMgr : Singleton<SheetTexMgr>: the sheet texture table, a map from a sheet name to its texture and border widths. A
 * SheetTex (game/a2d_sheet.h) points at its name's entry. C++ only.
 */

#include "types.h"
#include "game/singleton.h"
#include "msl/string.h"
#include "msl/tree_t.h"

struct ArcHdr;          /* game/fl_dvd.h */

class FL_Texture2DBase; /* game/fl_texture.h */

/* a sheet: its texture and the four border widths, which the ctor reads from the sheet's file name */
struct SheetTexMgrMapValue {
    FL_Texture2DBase* texture;  /* owned: the SheetTexMgr dtor deletes it */
    u8 top, bottom, left, right;
};

/* orders the names by strcmp */
struct SheetTexMgrMapCompare {
    u8 x;
    SheetTexMgrMapCompare() {}
    bool operator()(char* a, char* b) const { return strcmp(a, b) > 0; }
};

struct SheetTexMgr : Singleton<SheetTexMgr> {
    typedef std::map<char*, SheetTexMgrMapValue, SheetTexMgrMapCompare> Map;
    Map map;                    /* 0x04 the names and the values are owned */
    SheetTexMgr(ArcHdr* archive);
    ~SheetTexMgr();
    /* the name's sheet; a new name gets an empty one */
    SheetTexMgrMapValue* get(char* const& name) { return &map[name]; }
};

#endif
