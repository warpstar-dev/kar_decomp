#ifndef _GAME_A2D_SHEETTEX_H_
#define _GAME_A2D_SHEETTEX_H_

/* SheetTex: a sheet drawn from a texture of the SheetTexMgr.
 * A file that uses the windows too takes this through game/a2d_window.h: the records of FirstWindow's cast stand first. */

#include "game/a2d_sheet.h"
#include "game/a2d_sheettexmgr.h"

/* the sheet texture manager; its cast is the first use of the two records in every file that looks a sheet name up */
inline SheetTexMgr* GetSheetTexMgr() { return dynamic_cast<SheetTexMgr*>(Singleton<SheetTexMgr>::instance); }

inline SheetTexMgrMapValue* lookup(char* name)
{
    if (name != NULL)
        return GetSheetTexMgr()->get(name);
    return 0;
}

/* a sheet from the SheetTexMgr map */
class SheetTex : public Sheet {
public:
    SheetTex(char* name = 0) : id(lookup(name)) {}
    ~SheetTex() {}
    void set(char* name) { id = lookup(name); }
    void setName(char* name) { id = name != NULL ? GetSheetTexMgr()->get(name) : 0; }
    virtual s32 GetTop() const;
    virtual s32 GetBottom() const;
    virtual s32 GetLeft() const;
    virtual s32 GetRight() const;
    virtual void Draw(s32 x0, s32 y0, s32 x1, s32 y1) const;

    SheetTexMgrMapValue* id;    /* 0x04 the name's entry in the SheetTexMgr map */
};

#endif
