#ifndef GAME_IFLIB_H
#define GAME_IFLIB_H

/*
 * iflib.c (ifAddData asserts "iflib.c"): the HUD element helpers (0x80114010..0x8011582C) and the element user data.
 */

#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/gxcolor.h"
#include "game/sctypes.h"

/*
 * The HUD element user data ("info userdata", ifAddData): HSD_ObjAlloc'd from ifData_alloc_data, cleared to 0xE4 bytes and
 * attached as GObj user data class 0x1B (freed by ifFreeData).  kind / player / view_player = ifAddData's kind / player /
 * view_player, shown (set by ifAddData and ifSetVisible, cleared by ifSetHidden; ifRender / ifRenderIfVisible draw only while
 * it is set), scale / view_scale = the indicator scale (ifIndicatorInitScale / ifIndicatorUpdateScale).  From 0x14 on each element keeps its own fields: u.<IfWork member
 * of the ScInf archive set the element's creator builds from>.
 */
typedef struct IfData {
    /* 0x00 */ u8 pad0[4];
    /* 0x04 */ s32 kind;                 /* the element kind, ifAddData's kind */
    /* 0x08 */ u8 player : 4;            /* ifAddData's player: the player the element shows (gmGetRaceRank / gmGetRaceTime
                                          * / race.score / race.dist / best_lap / plGetPosition / plIsFallDeath of it)
                                          * */
    /* 0x08 */ u8 view_player : 2;       /* ifAddData's view_player: the player whose screen holds the element (ifRender scissors
                                          * to plGetViewIndex(it); ifCreatePlayerElement(it); IfWork per-view
                                          * gobj[it][..]) */
    /* 0x08 */ u8 shown : 1;             /* set by ifAddData / ifSetVisible, cleared by ifSetHidden; ifRender /
                                          * ifRenderIfVisible draw only while set */
    /* 0x08 */ u8 x8_7 : 1;
    u8 pad9[0xC - 0x9];
    /* 0x0C */ f32 scale;                /* the indicator's own scale factor: 1 (ifIndicatorInitScale / UpdateScale),
                                          * 0.4 + (1 - cur / max) in ifIndicatorScaleByDistance; the jobj gets
                                          * view_scale * scale */
    /* 0x10 */ f32 view_scale;           /* 1 / 0.85 / 0.7 by gmGetPlyViewNum (ifIndicatorInitScale) */
    /* 0x14 */ union {
        struct {                      /* ScInfBoost (ifCreateSpeedometerOuter, kind 1; proc ifUpdateBoostCharge) */
            s32 frame;                /* 0x14 the frame charge_jobjs show (ifUpdateElement): 0..99 from plGetCharge, then
                                       * counted on from 100 (back to 100 at 0x80) */
            s32 timer;                /* 0x18 frames since var_loop_jobj's animation was last restarted (at 60; 60 from the creator) */
            struct HSD_JObj* charge_jobjs[2]; /* 0x1C the two joints whose animation frame is the charge: GObj joints 1 / 2 or 2 / 3 (by kind and player count) */
            struct HSD_JObj* var_loop_jobj; /* 0x24: GObj joint 3 with gmGetPlyRiderKind(player) == 1, else NULL: its animation is restarted every 60 frames (timer) */
        } boost;
        struct {                      /* ScInfSpeed (ifCreateSpeedometerInner, kind 2; proc ifSpeedometerInnerThink) */
            s32 hidden;               /* 0x14 set while the rider walks (plCheckIsWalking / plIsKO): jobjs hidden */
            f32 needle_speed;         /* 0x18 the speed the needle shows, stepped at most 5 per frame towards the speed */
            struct HSD_JObj* needle;  /* 0x1C rotate.z = (30 - needle_speed) degrees; NULL unless the screen is unsplit */
            s32 digits[5];
            struct HSD_JObj* jobjs[5];
            s32 timer;                /* 0x48 frames since var_loop_jobj's animation was last restarted (at 60; 60 from the creator) */
            struct HSD_JObj* var_loop_jobj; /* 0x4C: rider kinds 1 / 2: its animation is restarted every 60 frames (timer) */
        } speed;
        struct {                      /* ScInfAbility* (ifCreateAbilityHUD, kind 6; proc ifAbilityThink) */
            s8 state;                 /* 0x14 the creator's state argument, then the proc's: the anim set index
                                       * (JObj_ReplaceAnimAll); 1 loops until plGetCopyKind and
                                       * plGetCopyShuffleKind both give -1, 2 plays out and removes the element (ifDestroyAbility) */
            u8 pad15[3];
            DynamicModelDesc** models;           /* 0x18 the ability's IfAbilitySceneSet scene_models entry */
        } ability;
        struct {                      /* ScInfRanking (ifCreatePlacementNumberElement, kind 8) */
            s32 digits[4];
            struct HSD_JObj* jobjs[4];
        } ranking;
        struct {                      /* ScInfLapcount (ifCreateLapNumElement, kind 9) */
            s8 var_open_ended;              /* 0x14: 0: the lap of gmGetLaps() with the total shown (rules 0 / 4 / 15), 1: the lap alone, up to 99 / 999 */
            s8 visible[5];            /* 0x15: the shown digits: 0 / 1 / 2 / 3 = jobjs[0..3] with a lap total, 4 / 2 / 3
                                       * = jobjs[2] / [3] / [4] when open-ended: GObj joint 3 + k with
                                       * IfWork.screen_split == 1, else 2 + k (ifCreateLapNumElement,
                                       * ifLapCountThink) */
            u8 pad1A[2];
            s32 digits[5];
            struct HSD_JObj* jobjs[5];
            struct HSD_JObj* var_shift_jobj;/* 0x44: moved 2.2 to the left each time another digit appears (ifLapCountThink); NULL in the split screens */
        } lapcount;
        struct {                      /* ScInfLaptime (ifRaceRecordCreate, kind 0xA) */
            s8 var_is_record;
            u8 pad15[3];
            s32 lap; /* the lap shown: gmGetRaceLapTime(player, lap) / gmSetRaceLapRecord(player, lap, 0) (ifracerecord.c) */
            s32 digit[8];
            struct HSD_JObj* jobj[8];
        } laptime;
        struct {                      /* ScInfLaprec (iflaprec.c, kind 0xB) */
            s32 best_lap; /* the best_lap[player] value last drawn (iflaprec.c redraws when it changes; 0 at create) */
            s32 digit[6];
            struct HSD_JObj* jobj[6];
        } laprec;
        struct {                      /* ScInfWrongway (ifwrongway.c, kind 0xD) */
            s8 retrigger; /* set when the creator finds the panel already up; the think restarts the anim with SFX_info_rev_beep while set, else destroys it */
        } wrongway;
        struct {                      /* ScInfWarningfall (ifwarningfall.c, kind 0xE) */
            s8 loops; /* 3 at create; one off each time the animation ends, destroyed at 0 (ifWarningFallThink) */
            u8 pad15[3];
            s32 siren_sfx; /* lbaudio_PlaySFXFullVolume(SFX_info_siren) track (ifwarningfall.c); ifDestroyWarningFall / ifDestroyAllWarningFall stop and clear it */
        } warningfall;
        struct {                      /* ScInfReadygo / Timeup / Finish (ifCreateReadyGoElement, kind 0xF) */
            s8 kind; /* the creator's kind (0 Readygo / 1 Timeup / 2 Finish: the IfWork.readygo archive index) */
        } readygo;
        struct {                      /* ScInfPlynum (ifplynum.c, kind 4) */
            s32 mode;                 /* 0x14 ifCreatePlyNum's mode (1 / 3 / 4 pick the placement in ifPlyNumGX) */
            s32 hidden;               /* 0x18 1 while plIsRiderMarkerVisible(target) is 0 (ifPlyNumThink); ifPlyNumGX skips mode 1 while set */
            s32 target;               /* 0x1C the player the number marks (ifCreatePlyNum's j) */
            s32 placed;               /* 0x20 ifPlyNumGX: cleared on pass 0, set once placed; the other passes draw only while
                                       * set; the plicon arrow of the same target shows only while it is 0 */
        } plynum;
        struct {                      /* ScInfPlicon (ifplyicon.c, kind 5) */
            s32 hidden;               /* 0x14 1 while plIsRiderMarkerVisible(target) is 0 (ifPliconThink); ifPliconGX skips it while set */
            s32 hit_anim;             /* 0x18 set when target's plGetHp drops below last_hp (anim 1 starts), cleared when it ends */
            s32 target;               /* 0x1C the player the icon marks (ifCreatePlIcon's j) */
            s32 placed;               /* 0x20 ifPliconGX: cleared on pass 0, set once placed; the other passes link only while set */
            f32 angle;                /* 0x24 signed horizontal angle to target (ifAdjustPliconEdge); < 0 picks side 2, else 3 */
            f32 last_hp;              /* 0x28 target's plGetHp on the last frame */
        } plicon;
        struct {                      /* ScInfMmapply (ifminimapdot.c, kind 0x13; ifCreateMiniMapDot) */
            s32 on_screen;            /* 0x14 cleared on GX pass 0, set once the marker projects onto the map
                                       * camera (ifMiniMapDotGX); the later passes draw only while it is set */
            s32 wait;                 /* 0x18 frames before the proc starts refreshing player (10 from the creator) */
            s32 slot;                 /* 0x1C the creator's index (IfWork.mmapply.gobj[slot]) */
            s32 player;               /* 0x20 gmGetMiniMapDotPly(slot), 5 = none: the player whose colour and position
                                       * the marker shows (gmGetPlyColor, plGetPosition) */
            Vec3 pos;                 /* 0x24 plGetPosition(player) at creation; drawn instead while player is 5
                                       * or during the intro */
        } mmapply;
        struct {                      /* ScInfMmapstart (ifmmapstart.c, kind 0x14) */
            s32 placed; /* cleared on GX pass 0, set once the start marker is projected; the later passes draw only while set (ifmmapstart.c) */
            s32 x18;
            s32 x1C;
            s32 x20;
            Vec3 x24;
        } mmapstart;
        struct {                      /* ScInfKeyPla (ifCreateKeyPla, kind 0x1D) */
            s32 level; /* (s32)(5 * plGetPlasmaChargeRatio) shown on level_jobj (ifKeyPlaThink) */
            s32 blink; /* frames since level changed: level_jobj steps back to level * 20 - 10 at 20 (then counts from 10) */
            f32 charge; /* last frame's plGetPlasmaChargeRatio value: gauge_jobj turns white when the charge drops */
            struct HSD_JObj* gauge_jobj; /* GObj joint 1, animated to 100 * charge */
            struct HSD_JObj* level_jobj; /* GObj joint 2, animated to level * 20 - 20 */
        } keypla;
        struct {                      /* ScInfGpos (ifCreatePlyViewPos, kind 0x23) */
            Vec3 pos[4];
            struct HSD_JObj* jobj[4];
        } gpos;
        struct {                      /* ScInfMapbase4 (ifCreateMapbase4, kind 0x24) */
            Vec3 start_pos; /* start_jobj's translation: the course-rate bar's 0 end (ifmapkirby4.c places the markers from it by gmGetRaceCourseRate) */
            Vec3 end_pos; /* end_jobj's translation: the bar's 1 end */
            struct HSD_JObj* start_jobj; /* GObj joint 2 */
            struct HSD_JObj* end_jobj; /* GObj joint 1 */
        } mapbase4;
        struct {                      /* ScInfIget*ct (ifigetct.c, kind 0x27) */
            s32 active;
        } igetct;
        struct {                      /* ScInfEventmarkct (ifCreateMessage, kind 0x29) */
            f32 angle;                /* eased toward the direction of pos each frame, angle_jobj's rotate.z (ifEventmarkCtThink) */
            struct HSD_JObj* angle_jobj; /* GObj joint 2: rotate.z = angle (ifEventmarkCtThink) */
            s32 digits[3];
            struct HSD_JObj* jobjs[3];
            Vec3 pos;                 /* the marked position (ifCreateMessage); its distance is shown in digits */
        } eventmarkct;
        struct {                      /* ScInfPause (ifCreatePause, kind 0x2A) */
            s32 cursor; /* gmGetPauseCursor() last shown on cursor_jobj (ifPauseThink) */
            struct HSD_JObj* kind_jobj; /* 0x18: shows frame kind + 1 (the pause kind) */
            struct HSD_JObj* cursor_jobj; /* GObj joint 2, paused on the cursor frame (ifCreatePause / ifPauseThink) */
        } pause;
        struct {                      /* ScInfHeight (ifheight.c, kind 0x2F; 0x2F is also the ScInfStarIcon element) */
            f32 shown_dist; /* race.dist[view_player] in feet (/ 0.304788) last drawn; redrawn on change, -1 at create (ifheight.c) */
            struct HSD_JObj* jobj[4];
        } height;
        struct {                      /* ScInfWidth (ifwidth.c, kind 0x30) */
            f32 shown_dist; /* the same (ifwidth.c) */
            struct HSD_JObj* jobj[6];
        } width;
        struct {                      /* ScInfDistance (ifdistance.c, kind 0x31) */
            f32 shown_dist; /* race.dist[player] in feet last drawn (ifdistance.c) */
            struct HSD_JObj* jobj[6];
        } distance;
        struct {                      /* ScInfStIcon (ifCreateStIcon, kind 0x32) */
            s32 shown_score; /* race.score[view_player] last drawn (-1 at create; ifStIconThink) */
            struct HSD_JObj* jobj[3];
        } sticon;
        struct {                      /* ScInfScoreHj (ifscorehj.c, kind 0x35) */
            f32 shown_dist; /* race.dist[player] in feet last drawn (ifscorehj.c) */
            struct HSD_JObj* jobj[4];
        } scorehj;
        struct {                      /* ScInfScoreAg (ifscoreag.c, kind 0x36) */
            f32 shown_dist; /* race.dist[player] in feet last drawn (ifscoreag.c) */
            struct HSD_JObj* jobj[6]; /* GObj joints 7..2: the thousands .. hundredths digits of shown_dist (ifscoreag.c) */
        } scoreag;
        struct {                      /* ScInfDamageP / DamageE (ifdamage.c, kind 0x3A) */
            u8 var_icon_kind;
            u8 slot; /* its IfWork.damage.gobj[player][slot] index (ifCreateHitIconElement; ifDamageThink clears it) */
            u8 frame; /* frames since create: anim paused at 0x12, resumed at 0x72, destroyed at 0x78 (ifDamageThink); slot 0 is reused when all eight are taken */
        } damage;
        struct {                      /* ScInfDmIcon (ifCreateDmIcon, kind 0x3D) */
            s32 icon_num; /* the icons placed so far: ifDmIconThink adds one while it is below race.score[player], at column it % 10, row it / 10 */
            f32 base_x; /* joint 1's world x: icon_num % 10 = 0 sits there (ifCreateDmIcon) */
            f32 base_y; /* joint 1's world y: row 0 */
            f32 step_x; /* column spacing: 2 with up to two views, else 1.5 */
            f32 step_y; /* row spacing (the same) */
            struct HSD_GObj* icons; /* the first ScInfDmIcon node GObj; the rest follow its IfDmIconNode.next chain (ifDmIconThink appends, ifDestroyDmIconTree destroys) */
        } dmicon;
        struct {                      /* ScInfPausect (ifCreatePauseCt, kind 0x41) */
            s32 cursor; /* gmGetPauseCursor() last shown on cursor_jobj (ifPauseCtThink) */
            struct HSD_JObj* kind_jobj; /* 0x18: shows frame kind + 1 (the pause kind) */
            struct HSD_JObj* cursor_jobj; /* paused on the cursor frame (ifCreatePauseCt / ifPauseCtThink) */
            struct HSD_JObj* var_middle_choice_jobj; /* GObj joint 5: hidden where the cursor skips entry 1 (City Trial modes 0 and 2: ifCreatePauseCt, gmPauseThink) */
            Vec3 pos[4];
            struct HSD_JObj* jobjs[4];
        } pausect;
        struct {                      /* ScInfPausepmct (ifCreateStatChart, kind 0x42) */
            Vec3 pos[9];
            struct HSD_JObj* jobj[9];
        } pausepmct;
        struct {                      /* ScInfPausegaugect (ifCreatePauseGaugeCt, kind 0x43): one bar of the pause stat chart */
            s32 stat;                 /* 0x14 the stat it shows (0..8; IfWork.pausegaugect.gobj[view_player][stat], the
                                       * plGetCityStatNum / ifDestroyPauseGaugeCt stat index) */
            u8 pad18[0x24 - 0x18];
            struct HSD_JObj* gauge;   /* 0x24 animated to the value while it is > 0 */
            struct HSD_JObj* ones;    /* 0x28 the value's ones digit */
            struct HSD_JObj* tens;    /* 0x2C the tens digit (frame 10: the minus of -9..-1) */
            struct HSD_JObj* minus;   /* 0x30 shown only for values <= -10 */
        } pausegaugect;
        struct {                      /* ScInfCitymapevent (ifcitymapevent.c, kind 0x45) */
            s32 placed; /* cleared on GX pass 0, set once the event position is projected onto the map camera; the later passes draw only while set (ifcitymapevent.c) */
            Vec3 pos;
        } citymapevent;
        struct {                      /* ScInfMapbase (ifCreateMapbase, kind 0x49) */
            Vec3 pos[4];
        } mapbase;
        struct {                      /* ifCreateTimer (kind 3; no archive name: named after its creator) */
            s32 digits[6];
            struct HSD_JObj* jobjs[6];
        } timer;
        struct {                      /* ifInitMapCamera / ifCreateCourseLineMap, kind 0x10 */
            s8 var_top_view;
            u8 pad15[3];
            f32 pitch; /* eye elevation angle: eye y = 80 sin(pitch), z = 80 cos(pitch) cos(yaw) (ifcamera.c) */
            f32 yaw; /* eye azimuth angle: eye x = 80 sin(yaw) */
            f32 x20;
            Vec3 eye;
            Vec3 step;                /* 0x30: the eye's per-frame step (ifMapCameraThink, the map camera's proc) */
        } map;
        struct {                      /* ifCreateCourseLineMap (kind 0x10): the course line map */
            s8 kind;                  /* the creator's argument */
            u8 pad15[3];
            f32 scale;                /* times grGetStageMinimapScale (ifCourseLineMapBuildLines) */
            Vec3* lines[50];          /* one point strip per course spline, NULL past connect_spl->spline->num
                                       * (built by ifCourseLineMapBuildLines, drawn by ifCourseLineMapGX); fills the element to 0xE4 */
        } courseline;
        struct {                      /* ifCreateEventCt (kind 0x28) */
            s8 shown;
            u8 pad15[3];
            s32 kind;
            s32 text_time;               /* frames the event text stays; at 1 it goes and the end animation plays */
        } prediction;
        struct {                      /* ifCreateTargetFlightPointsElement (kind 0x34) */
            s32 shown_score; /* race.score[player] last drawn (-1 at create; ifScorePsThink) */
            struct HSD_JObj* jobj[3];
        } targetflight;
        struct {                      /* ScInfEnemyAbility (ifCreateEnemyAbility, kind 0x17): IfWork.enemyability.gobj[player][slot] */
            s32 slot;                 /* 0x14 its gobj[][] index */
            s32 placed;               /* 0x18 ifEnemyAbilityGX: set once pass 0 has placed it over the enemy; the other passes
                                       * draw it only then */
            s32 hidden;                  /* set by ifHideEnemyAbilityForEnemy (Game_HideEnemyAbility, Enemy_Hide), cleared by ifShowEnemyAbilityForEnemy (Game_ShowEnemyAbility) for every icon of that enemy; 0x1C ifEnemyAbilityGX skips it while set */
            struct HSD_GObj* enemy;   /* 0x20 the enemy GObj it marks (ifCreateEnemyAbility's argument) */
        } enemyability;
        struct {                      /* ifCreateBoxIndicator (kind 0x19; GX ifBoxIndicatorGX) */
            s32 slot;                 /* 0x14 its IfWork.boxct.gobj[][] index */
            s32 placed;               /* 0x18 ifBoxIndicatorGX: set once pass 0 has placed it over the item; the other
                                       * passes draw it only then */
            struct HSD_GObj* item;    /* 0x1C the item GObj it marks (ifCreateBoxIndicator's argument) */
        } boxindicator;
        struct {                      /* ScInfKeyBom (ifkeybom.c, kind 0x1C) */
            s32 frame; /* the charge frame shown: (s32)(6 * plGetBombChargeRatio) * 10 (ifKeyBomThink) */
            s32 blink; /* counts 0..4 at full charge: blink_jobj white at 4, black at 5 (back to 0) */
            s32 timer; /* 0x78 at create; counted down once the copy kind is no longer COPYKIND_BOMB, destroyed at 0 */
            struct HSD_JObj* blink_jobj; /* GObj joint 1 whose material diffuse blinks */
        } keybom;
        struct {                      /* ScInfHp* (ifCreateHPBar, kind 0xC; proc ifHPThink) */
            s8 var_snap_timer;                   /* 0x14 counted down while >= 0 (5 from the creator, 1 while the rider is gone);
                                       * meanwhile the bars take the plGetHp / plGetHpMax values directly */
            s8 blink;                 /* 0x15 the blink counter of the damage flash / low-HP (ratio <= 0.25) frame 20 */
            u8 pad16[2];
            s32 damage_timer;         /* 0x18 frames left of the damage animation (15 when HP drops) */
            s32 damaged;              /* 0x1C the damage animation runs */
            s32 visible;              /* 0x20 ifHpGX renders only while set (RiderGObj_IsOnMachine of the rider) */
            s32 sfx_track;            /* 0x24 the SFX_city_kaifuku_lp track while HP refills, -1 = none */
            s32 sfx_timer;            /* 0x28 frames before that sound may stop (12) */
            f32 hp;                   /* 0x2C shown HP, stepped 5 per frame towards plGetHp */
            f32 hp_trail;             /* 0x30 the trailing bar: +4 / -0.25 per frame towards plGetHp, <= hp_max */
            f32 hp_max;               /* 0x34 shown HP maximum, stepped 5 per frame towards plGetHpMax */
            f32 prev_hp;              /* 0x38 last frame's plGetHp */
            struct HSD_JObj* hp_jobj;    /* 0x3C translate Y = 0.05 * hp */
            struct HSD_JObj* max_jobj;   /* 0x40 translate Y = 0.05 * hp_max */
            struct HSD_JObj* trail_jobj; /* 0x44 translate Y = 0.05 * hp_trail */
            struct HSD_JObj* bar_jobj;   /* 0x48 its material diffuse takes the HP ratio's palette colour */
            struct HSD_JObj* color_jobj;        /* 0x4C animated to the player colour frame (gmGetColorAnimFrame(gmGetPlyColor)) */
        } hp;
        struct {                      /* ScInfSpPos (ifCreateLegendaryPiecesPositionModel, kind 0x3B) */
            struct HSD_JObj* jobj[6];
            struct HSD_GObj* hydra_parts[3]; /* the ScInfSpHydraA..C part elements, filled in order as plGetHydraBits gains bits (ifCreateLegendaryPiecesHydraPart); part kind in u.sppart.kind */
            struct HSD_GObj* dragoon_parts[3]; /* the same for the ScInfSpDragoonA..C parts and plGetDragoonBits (ifCreateLegendaryPiecesDragoonPart) */
            struct HSD_GObj* efx; /* the ScInfSpEfx element made with each new part, destroyed with the parts (ifLegendaryPiecesThink / ifDestroyAllLegendaryPieces) */
            u8 hydra_bits; /* the plGetHydraBits value last shown (ifLegendaryPiecesThink adds / removes the changed parts, then stores it) */
            u8 dragoon_bits; /* the same for plGetDragoonBits */
        } sp;
        struct {                      /* a legendary piece part element (ifCreateLegendaryPiecesHydraPart, kind 0x3B) */
            u8 kind; /* the part kind: i for a Hydra part, i + 10 for a Dragoon part (ifCreateLegendaryPiecesHydraPart / ifCreateLegendaryPiecesDragoonPart; ifLegendaryPiecesThink removes by it) */
            u8 x15;
            u16 x16;
        } sppart;
        struct {                      /* ScInfResultfree (ifCreateResultFree, kind 0x44) */
            s32 cursor; /* gmGetPauseCursor() last shown on cursor_jobj (ifResultFreeThink) */
            s32 digit[6];
            struct HSD_JObj* cursor_jobj; /* GObj joint 7, paused on the cursor frame (ifCreateResultFree / ifResultFreeThink) */
            struct HSD_JObj* jobj[6];
        } resultfree;
        struct {                      /* ScInfResulttimescore (ifCreateResultTimeScore, kind 0x46) */
            s32 digit[6];
            struct HSD_JObj* jobj[6];
        } resulttimescore;
        struct {                      /* ScInfMapkirby4 / Mapd4 / Mapm4 (ifCreateMapkirby4, kind 0x25): x18 = the port too */
            s32 timer; /* 0xF0 at create (ifCreateMapkirby4), counted down while > 0 (ifMapkirby4Think) */
            s32 x18;
            s32 port; /* the creator's port: gmGetRaceCourseRate / race.lap / gmGetRaceRank of it (ifMapkirby4Think) */
            f32 var_rate_limit;
        } map4;
        struct {                      /* the City Trial stat display (ifCreateCityStats, kind 0; proc ifCityStatsThink) */
            s8 abilityKind;           /* the kind ifCreateAbilityHUD last showed (plGetCopyShuffleKind / plGetCopyKind), -1 = none */
            s8 keylever_shown; /* the plIsShowKeylever(player) value (RdWork show_keylever) last seen while the copy kind is COPYKIND_SLEEP; ifCreateKeyLever runs when it turns on */
            u8 pad16[2];
            f32 keybom_shown; /* 1.0 once ifCreateKeyBom ran for COPYKIND_BOMB; cleared with another copy kind and by ifClearCityStatsKeyBomShown (ifDestroyKeyBom) */
            f32 keypla_shown; /* 1.0 once ifCreateKeyPla ran for COPYKIND_PLASMA; cleared with another copy kind and by ifClearCityStatsKeyPlaShown (ifDestroyKeyPla) */
            u8 x20;
            s8 shown[9];              /* 0x21 the stat values on screen, stepped one per arrow towards plGetAllStats:
                                       * PlBlk24 entries 6, 2, 1, 3, 4, 0, 7, 5, 8 (the ifCreateIgetCt index) */
            s8 allUpCount;            /* 0x2A the plGetAllUpCollected count shown (steps every stat at once) */
            u8 pad2B;
            s32 arrowTimer;           /* 0x2C frames left before the next arrow (30 after each ifCreateIgetCt) */
            struct HSD_GObj* var_box_items[32]; /* 0x30 the box items that have a box indicator (ifUpdateVisibleItemIcons) */
        } citystats;
        u8 raw[0xE4 - 0x14];
    } u;
} IfData; /* size 0xE4 */

/* The user data of one ScInfDmIcon GObj (ifDmIconThink: HSD_ObjAlloc'd from ifDmIcon_alloc_data): the dmicon element that owns it and
 * the next icon of the chain (ifDmIconGX draws an icon while its owner is shown). */
typedef struct IfDmIconNode {
    /* 0x0 */ IfData* data;
    /* 0x4 */ struct HSD_GObj* next;
} IfDmIconNode;

#ifdef __cplusplus
extern "C" {
#endif

/* hud element helpers (ifcommon, 0x80114BA4..0x8011582C); the data block is the element's user data. */
void JObj_ReplaceAnimAll(struct HSD_JObj* jobj, s32 idx, struct DynamicModelDesc* set, f32 frame, f32 rate);
void JObj_ReplaceMatAnimAll(struct HSD_JObj* jobj, DynamicModelDesc* matanim, f32 frame, f32 rate);
IfData* ifAddData(struct HSD_GObj* gobj, s32 kind, s32 player, s32 view_player);
void ifSetVisible(struct HSD_GObj* gobj);
void ifSetHidden(struct HSD_GObj* gobj);
void ifDestroyGObj(struct HSD_GObj* gobj);
void ifRenderIfVisible(struct HSD_GObj* gobj, u32 pass);
void ifRender(struct HSD_GObj* gobj, u32 pass);
/* iflib.c's indicator scale setup (scale = 1, view_scale by player count) */
void ifIndicatorInitScale(struct HSD_GObj* gobj);
/* and its per-frame update (scale = 1, jobj's scale = view_scale * scale) */
void ifIndicatorUpdateScale(struct HSD_GObj* gobj, struct HSD_JObj* jobj);

/* the rest of ifcommon (0x80114010..0x8011582C), in the callers' form (element GObj creators return the GObj). */
void ifCreateEventMessage(struct Vec3* pos);
void ifSetEventMessagePos(struct Vec3* pos);
void ifDestroyEventMessage(void);
struct HSD_GObj* ifCreateGObjEx(struct HSD_Joint* desc, u8 p_link, u8 gx_link, u8 priority);
struct HSD_GObj* ifCreateGObj(struct HSD_Joint* desc);
struct HSD_GObj* ifCreatePlayerGObj(s32 idx, struct HSD_Joint* desc);
struct HSD_GObj* ifCreatePlayerElementAtPos(s32 player, struct HSD_Joint* desc, void* cb, u8 priority);
struct HSD_GObj* ifCreatePlayerElement(s32 player, struct HSD_Joint* desc);
void ifUpdateElement(struct HSD_JObj* jobj, s32 frame);
void JObj_SetTOBJAnimFrameAndRate(struct HSD_JObj* jobj, s32 frame, f32 rate);
void JObj_PauseTOBJAnimOnFrame(struct HSD_JObj* jobj, s32 frame);
void JObj_SetMObjAnimFrameAndRate(struct HSD_JObj* jobj, s32 frame, f32 rate);
/* the other iflib functions. */
void ifCreateTimeUp(s32 player);
void ifStopAllHpSfx(void);
void ifCreateFinish(s32 player);
void ifCreateTimeAttackResult(s32 idx);
void Game_CreateEnemyAbility(struct HSD_GObj* gobj);
void Game_DestroyEnemyAbility(struct HSD_GObj* gobj);
void Game_ShowEnemyAbility(struct HSD_GObj* gobj); /* the callers pass the enemy GObj (Enemy_Show); forwards to ifShowEnemyAbilityForEnemy */
void Game_HideEnemyAbility(struct HSD_GObj* gobj); /* forwards to ifHideEnemyAbilityForEnemy (Enemy_Hide) */
void fn_Game_DestroyBoxCt(struct HSD_GObj* gobj);
void ifDestroyAllStadiumHUD(void);
void ifFreeData(void* data);
f32 ifGetViewScale(void);
void ifIndicatorScaleByDistance(struct HSD_GObj* gobj, struct HSD_JObj* jobj, f32 cur, f32 max);
s32 ifIndicatorIsInView(u8 mode, s32 player, struct Vec3* pos, f32 top, f32 bottom, f32 left, f32 right);

void ifDestroyAbility(s8 i);
void ifLapCountThink(struct HSD_GObj* gobj);
void ifCourseLineMapDrawPlane(struct HSD_GObj* gobj, s32 mode, GXColor* col);
void ifCourseLineMapBuildLines(IfData* d);
void ifCourseLineMapGX(struct HSD_GObj* gobj, u32 pass);
void ifMmapstartThink(struct HSD_GObj* gobj);
void ifDestroyEnemyAbilityForEnemy(struct HSD_GObj* gobj);
void ifBoxIndicatorThink(struct HSD_GObj* gobj);
void ifDestroyBoxCtForItem(struct HSD_GObj* gobj);
void ifWarpstarCtGX(struct HSD_GObj* gobj, u32 pass);
void ifKeyPlaThink(struct HSD_GObj* gobj);
void ifBoostBreakThink(struct HSD_GObj* gobj);
void ifWalkKbyThink(struct HSD_GObj* gobj);
void ifCitymapEventThink(struct HSD_GObj* gobj);
void ifMapbaseGX(struct HSD_GObj* gobj, u32 pass);
void ifPlyNmThink(struct HSD_GObj* gobj);
void ifMapkirby4Think(struct HSD_GObj* gobj);
void ifIgetCtThink(struct HSD_GObj* gobj);
void ifEventCtThink(struct HSD_GObj* gobj);
void ifCreatePauseGaugeCt(s32 a, s32 b, int stat); /* int: the definition's colouring needs it */
void ifReplayThink(struct HSD_GObj* gobj);
void ifResultTimeNewThink(struct HSD_GObj* gobj);
void ifLegendaryPiecesPartThink(struct HSD_GObj* gobj);
void ifCreateLegendaryPiecesHydraPart(struct IfData* self, s32 kind);
void ifLegendaryPiecesThink(struct HSD_GObj* gobj);
void ifDmIconAnimProc(struct HSD_GObj* gobj);
void ifDmIconGX(struct HSD_GObj* gobj, u32 pass);
void ifDmIconThink(struct HSD_GObj* gobj);
void ifReadyGoThink(struct HSD_GObj* gobj);

void ifDestroyDmIconTree(struct HSD_GObj* g);
void ifRetireThink(struct HSD_GObj* gobj);
void ifCreateLegendaryPiecesDragoonPart(IfData* self, s32 kind);

struct HSD_GObj;
struct HSD_GObj* ifCreateGObjCustomGX(s32 unused, void* desc, void* cb);

extern struct HSD_ObjAllocData ifDmIcon_alloc_data;

#ifdef __cplusplus
}
#endif

#endif
