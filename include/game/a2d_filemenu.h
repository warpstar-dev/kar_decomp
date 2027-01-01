#ifndef _GAME_A2D_FILEMENU_H_
#define _GAME_A2D_FILEMENU_H_

/* The members of WidgetFileFolder (game/a2d_filefolder.h) that its owners expand, and the tuning table behind them. */

#include "game/a2d_filefolder.h"
#include "game/a2d_tuningdb.h"

inline TuningDB* GetTuningDB() { return dynamic_cast<TuningDB*>(Singleton<TuningDB>::instance); }

struct WidgetFileFolder::LoadFileMenu::LoadFileName : WidgetFileFolder::FileName {
    LoadFileName(CARDStat* stat) : FileName(stat) {}
    virtual void Activate(Window* win, s32 x, s32 y)
    {
        TuningDB_Load(GetTuningDB(), name);
        win->Close();
    }
};

inline WidgetFileFolder::RemoveFileMenu::RemoveFileName::RemoveFileName(CARDStat* stat) : FileName(stat) {}
inline WidgetFileFolder::FileName* WidgetFileFolder::LoadFileMenu::CreateFileName(CARDStat* stat) { return new LoadFileName(stat); }
inline WidgetFileFolder::FileName* WidgetFileFolder::RemoveFileMenu::CreateFileName(CARDStat* stat) { return new RemoveFileName(stat); }
/* last: its users call it */
inline WidgetFileFolder::FileName::FileName(CARDStat* stat) : WidgetLabel("") { setFile(stat); }

#endif
