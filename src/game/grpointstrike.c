#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/grcommon.h"
#include "game/grglobal.h"
#include "game/grpointstrike.h"
#include "game/gryakubreakhpcoll.h"

/* grpointstrike.c: grpointstrike_InitPanelHandles places the Point Strike panels on random stage joints. */
#define GR_POINT_STRIKE_SELECT_MAX 0x32
#define GR_YAKU_KIND62_COLLISION_TRIGGER 0x3E
#define GR_YAKU_KIND63_PROXIMITY_ANIM_TRIGGER 0x3F
static HSD_GObj* create_panel(GrGlobal* gp, GrPointStrikePanelEntry* entry, s32 joint)
{
    HSD_GObj* panel;
    switch (entry->kind) {
    case GR_YAKU_KIND62_COLLISION_TRIGGER:
        panel = grYakuPointPanel_Create(gp->main, entry->effect_index, joint, entry->param);
        break;
    case GR_YAKU_KIND63_PROXIMITY_ANIM_TRIGGER:
        panel = grYakuPointTarget_Create(gp->main, entry->effect_index, joint, entry->param);
        break;
    default:
        __assert("grpointstrike.c", 0x20, "0");
        panel = NULL;
        break;
    }
    return panel;
}
static void place_panels(GrGlobal* gp, GrPointStrikePanelData* panel_data)
{
    s32 select[GR_POINT_STRIKE_SELECT_MAX];
    s32 panel_num;
    s32 group;
    s32 i;
    GrPointStrikePanelEntry* entry;
    HSD_GObj* panel;

    panel_num = 0;
    grClearPicks(select, GR_POINT_STRIKE_SELECT_MAX);
    for (group = 0; group < panel_data->entry_num; group++) {
        entry = &panel_data->entry[group];
        for (i = 0; i < entry->count; i++) {
            s32 selected = grPickUnused(select, HSD_Randi(panel_data->joint_num - panel_num), GR_POINT_STRIKE_SELECT_MAX);
            s32 joint = panel_data->joint[selected];

            panel = create_panel(gp, entry, joint);
            panel_num++;
            if (gp->ls.pointStrike.panel_num >= Gr_PointStrikePanel_Max) {
                __assert("grpointstrike.c", 0x3B, "gp->ls.pointStrike.panel_num < Gr_PointStrikePanel_Max");
            }
            gp->ls.pointStrike.panel[gp->ls.pointStrike.panel_num++] = panel;
        }
    }
    if (panel_num != panel_data->joint_num) {
        __assert("grpointstrike.c", 0x40, "panel_num == panel_data->joint_num");
    }
}

void grpointstrike_InitPanelHandles(GrGlobal* gp)
{
    GrStadiumData* stadium_data;
    GrPointStrikeData* point_strike;
    BOOL has_point_strike;

    stadium_data = gp->data->stadium_data;
    has_point_strike = FALSE;
    if (stadium_data != NULL && stadium_data->kind == GrSDK_PointStrike) {
        has_point_strike = TRUE;
    }

    if (!has_point_strike) {
        __assert("grpointstrike.c", 0x4C,
                    "stadium_data && stadium_data->kind == GrSDK_PointStrike");
    }

    gp->ls.pointStrike.panel_num = 0;
    point_strike = stadium_data->pointStrike;
    place_panels(gp, &point_strike->panel_sets[0]);
    place_panels(gp, &point_strike->panel_sets[1]);
}

