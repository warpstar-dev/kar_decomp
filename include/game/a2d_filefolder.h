#ifndef _GAME_A2D_FILEFOLDER_H_
#define _GAME_A2D_FILEFOLDER_H_

/* WidgetFileFolder: loads, removes and saves the tuning tables (game/a2d_tuningdb.h) on the memory card. */

#include "dolphin/card.h"
#include "game/a2d_entry.h"
#include "game/a2d_menufolder.h"
#include "msl/string.h"

struct WidgetFileFolder : WidgetMenuFolder {
    /* a file of the card */
    struct FileName : MenuItem, WidgetLabel {
        void setName(const char* s)
        {
            strncpy(name, s, 0x20);
            setText(name);
        }
        void setFile(CARDStat* stat) { setName(stat->fileName); }
        FileName(CARDStat* stat);
        ~FileName() {}

        char name[0x20];                    /* 0x4C */
    };

    /* the files of the card, read when the folder opens */
    struct FileMenu : WidgetMenuFolder {
        FileMenu(char* name);
        ~FileMenu() {}
        virtual void Activate(Window* win, s32 x, s32 y);
        virtual void OnWindowClose(Window* window);
        virtual FileName* CreateFileName(CARDStat* stat) = 0;
    };

    struct LoadFileMenu : FileMenu {
        struct LoadFileName;
        LoadFileMenu();
        ~LoadFileMenu() {}
        virtual FileName* CreateFileName(CARDStat* stat);
    };

    struct RemoveFileMenu : FileMenu {
        struct RemoveFileName : FileName {
            RemoveFileName(CARDStat* stat);
            ~RemoveFileName() {}
            virtual void Activate(Window* win, s32 x, s32 y);
        };
        RemoveFileMenu();
        ~RemoveFileMenu() {}
        virtual FileName* CreateFileName(CARDStat* stat);
    };

    struct SaveMenu : WidgetMenuFolder {
        SaveMenu();
        ~SaveMenu()
        {
            for (u32 i = 0; i < buttons.size; i++)
                delete buttons.data[i];
        }
        virtual void Update(Window* window, s32 x, s32 y);

        WidgetEntryBasicFolder entry;       /* the file's name */
        Vector<WidgetButton*> buttons;      /* owned: a switch per tuning value */
        WidgetButtonLabel label;            /* pressed: save */
        s32 timer;
    };
    WidgetFileFolder(char* name);
    ~WidgetFileFolder() {}

    LoadFileMenu load;
    RemoveFileMenu remove;
    SaveMenu save;
};

#endif
