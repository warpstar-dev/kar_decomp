#ifndef GAME_ITCOMMONSTATE_H
#define GAME_ITCOMMONSTATE_H

/* the callbacks of the states every item kind shares: the rows of itCommon_StateTable (itstatetable.c); every one is an
 * ItWorkFn */

struct HSD_GObj;

void itExpire_Anim(struct HSD_GObj* gobj);
void itExpire_Phys(struct HSD_GObj* gobj);
void itExpire_Coll(struct HSD_GObj* gobj);
void itExpire_PostColl(struct HSD_GObj* gobj);

void itBreak_Anim(struct HSD_GObj* gobj);
void itBreak_Phys(struct HSD_GObj* gobj);
void itBreak_Coll(struct HSD_GObj* gobj);
void itBreak_PostColl(struct HSD_GObj* gobj);

void fn_itAttach_Anim(struct HSD_GObj* gobj);
void fn_itAttach_Phys(struct HSD_GObj* gobj);
void fn_itAttach_Coll(struct HSD_GObj* gobj);
void itAttach_PostColl(struct HSD_GObj* gobj);

extern struct ItStateDesc itCommon_StateTable[];

#endif
