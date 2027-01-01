#ifndef _GAME_A2D_SELECTMODE_H_
#define _GAME_A2D_SELECTMODE_H_

/* SelectMode: the "調整用ゲーム入り口" (game entrance for tuning) debug scene: the course, the rules and the four ways to start. */

#include "game/a2d_menufolder.h"

struct SelectMode {
    struct Rule : WidgetMenuFolder {
        Rule(struct RaceInfo* info);
        ~Rule() {}

        WidgetScale lapNum;
        WidgetButtonSet join, cpu;                  /* together RacePlayerInfo::kind: 0 human, 1 CPU, 2 not taking part */
        WidgetButtonSet radioControl;               /* labelled スター */
        WidgetScaleSet handicap, cpuLevel, color;
        WidgetButtonSet rumble;
        WidgetSpinBox cameraKind, cameraAngle, itemAmount, itemKind, yakumono, boostMode;
        WidgetButton starSlip, blast, altBgm;
    };

    struct ItemOptionScale : WidgetMenuFolder {
        ItemOptionScale();
        ~ItemOptionScale() {}

        WidgetScale few, normal, many;
    };

    struct ItemKirbyScale : WidgetMenuFolder {
        ItemKirbyScale();
        ~ItemKirbyScale() {}

        WidgetScale fourPlayers, threePlayers, twoPlayers;   /* taking part */
    };

    struct ItemCourseScale : WidgetMenuFolder {
        ItemCourseScale();
        ~ItemCourseScale() {}

        WidgetScale grass, sand, sky, fire, light, water, metal;
    };

    struct ItemScaleTop : WidgetMenuFolder {
        ItemScaleTop();
        ~ItemScaleTop() {}

        ItemOptionScale optionScale;
        ItemKirbyScale kirbyScale;
        ItemCourseScale courseScale;
    };

    struct ItemRandSeed : WidgetMenuFolder {
        ItemRandSeed();
        ~ItemRandSeed() {}

        WidgetScale grass, sand, sky, fire, light, water, metal;
    };

    struct GimmickRandSeed : WidgetMenuFolder {
        GimmickRandSeed();
        ~GimmickRandSeed() {}

        WidgetScale grass, sand, sky, fire, light, water, metal;
    };
    SelectMode(struct RaceInfo* info);
    virtual ~SelectMode() {}
    bool Update();
    void Draw();

    struct RaceInfo* info;                  /* 0x0004 the game setup it edits */
    StdWindowMgr winMgr;                    /* 0x0008 */
    WidgetSpinBox course;                   /* 0x010C "コース" */
    WidgetButtonLabel entry;                /* 0x02A0 "調整用ゲーム入り口" */
    Rule rule;                              /* 0x02F0 */
    ItemScaleTop itemScale;                 /* 0x15F8 */
    ItemRandSeed itemRandSeed;              /* 0x29DC */
    GimmickRandSeed gimmickRandSeed;        /* 0x32A4 */
    WidgetButtonLabel topRide;              /* 0x3B6C "ウエライド" */
    WidgetButtonLabel timeAttack;           /* 0x3BBC "タイムアタック" */
    WidgetButtonLabel freeRun;              /* 0x3C0C "フリーラン" */
    WidgetButtonLabel autoDemo;             /* 0x3C5C "オートデモ" */
    WidgetButtonLabel quit;                 /* 0x3CAC "終了" */
    WidgetMenuBox box;                      /* 0x3CFC */
    kar::auto_ptr<WinTag> panel;            /* 0x3D90 */
    char title[0x40];                       /* 0x3D94 the build's date and time */
};                                          /* 0x3DD4 */


#endif
