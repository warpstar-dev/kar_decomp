#ifndef GAME_MNLIB_H
#define GAME_MNLIB_H

/*
 * mnlib.c (src/game/mnlib.c, 0x80131318-0x80139000): menu GObj helpers. mnCreateGObj/mnCreateElementGObj build a menu
 * GObj from a joint desc (GObj class 0x26, GX link mnElementGX), mnAddElementData attaches the 0x1F0-byte user data
 * (MnObjHead + a menu tail), Hide/Show toggle MnObjHead.visible, and
 * JObj_AddAnimSetFrameAndRate/JObj_SetFrameAndRate/JObj_SetFrameAndRateTOBJ/JObj_SetFrameAndRateMOBJ (re)start
 * joint/material/shape animations.
 *
 * Prototypes are spelled as their callers compile them (the desc argument is the joint of a scene-model set's
 * DynamicModelDesc, mnAddAnim's anim the DynamicModelDesc itself;
 * mnAddElementData returns the user data as void*, each menu views the tail its own way).
 *
 * The prototypes are the definitions' forms with these exceptions, which keep the callers' form because a caller's object changes
 * under the definition's s8 (every parameter was tested on its own): the result and stadium-result setters (icon ids go in as s32,
 * places and win counts as u8), the ready marks of two and four players, the select screens' board kind, handicap level, join
 * mark and course cursor (u8). mnlib.c therefore does not include this header.
 */

#include "types.h"
#include "sysdolphin/baselib/hsdtypes.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "game/mnlibtypes.h"

struct HSD_Archive;



HSD_GObj* mnCreateElementGObj(HSD_Joint* desc);
HSD_GObj* mnCreateGObj(HSD_Joint* desc, u8 gx_link, u8 gx_prio);
void mnAddAnim(HSD_JObj* jobj, DynamicModelDesc* anim, f32 frame, f32 rate);
void* mnAddElementData(struct HSD_GObj* gobj, s32 kind);
void mnShowElement(HSD_GObj* gobj);
void mnHideElement(HSD_GObj* gobj);
void JObj_SetFrameAndRate(HSD_JObj* jobj, int frame, f32 rate);
void JObj_SetFrameAndRateTOBJ(HSD_JObj* jobj, int frame, f32 rate);
void JObj_SetFrameAndRateMOBJ(HSD_JObj* jobj, int frame, f32 rate);

/* the menu camera proc (mnCObjThink). */
void mnCObjThink(HSD_GObj* gobj, u32 pass);

/* mnlib.c's call-through wrappers (0x80131F38..0x80138490, `void T(args) { menu_fn(args); }`): the game side (gmrace,
 * ...) reaches the menus' setters through these.  Most take their menu callee's parameters and are one pass-through
 * call; some make several calls or pass changed arguments (MainMenu_UpdateModeMenu,
 * CitySelect_SetSelplyCursor1CtPosBar). */
void MainMenu_SetMovieMode(s8 a);
void MainMenu_DeselectCursor(s8 a, s8 b);
void MainMenu_InitOptionVisibility(s8 a, s8 b);
void MainMenu_SetOptionNameFrame(s8 a, s8 b, s8 c, s8 e);
void MainMenu_DeselectOption(s8 a, s8 b);
void MainMenu_CreateOpdelwin(s8 a, s8 b);
void MainMenu_SetOpdelwinChoice(s8 a, s8 b);
void MainMenu_CreateOprumcont(s8 i);
void MainMenu_EnterOprum(s8 a, s8 b, s8 c);
void fn_MainMenu_StartOprumcontRumble(s8 i);
void MainMenu_DestroyOprumcont(s8 i);
void MainMenu_CreateOprumnocon(s8 i);
void MainMenu_DestroyOprumnocon(s8 i);
void MainMenu_SetOprumonoff(s8 i, s8 f);
void fn_Settings_CreateSelruleFpos(s8 a, s8 b);
void fn_Settings_SelectSelruleFrame(s8 row, s8 col);
void fn_Settings_DeselectSelruleFrame(s8 row, s8 col);
void AirRideSettings_SetSelruleFrameLabel(s8 row, s8 col, s8 label);
void fn_Settings_CreateSelruleFrame2(s8 i, s8 a);
void fn_Settings_SelectSelruleFrame2(s8 i);
void fn_Settings_DeselectSelruleFrame2(s8 i);
void fn_Settings_CreateSelruleContents(s8 a, s8 b, s8 c, s8 d);
void fn_Settings_SetSelruleContentsLabel(s8 row, s8 col, s8 alt, s8 label);
void mnShowOption(s8 row, s8 col, s8 alt);
void fn_Settings_HideSelruleContents(s8 row, s8 col, s8 alt);
void fn_Settings_SelectSelruleContents(s8 row, s8 col, s8 alt);
void fn_Settings_DeselectSelruleContents(s8 row, s8 col, s8 alt);
void fn_Settings_CreateSelruleNum(s8 row, s8 col, s8 value, s8 digit);
void CitySettings_CreateSelruleStadium(s8 row, s8 col, s8 index);
void CitySettings_SetSelruleStadiumGroup(s8 arg);
void fn_Settings_CreateSelruleCursor(s8 a, s8 b, s8 c, s8 d);
void fn_Settings_SetSelruleCursorPos(s8 a, s8 b, s8 c);
void fn_Settings_SetSelruleCursorFrame(s8 a);
void AirRideSelect_CreateSelmapRaceTimeText(s8 a, s8 b, s8 c, s8 e);
void AirRideSelect_CreateSelmapLapTimeText(s8 a, s8 b, s8 c);
void AirRideSelect_CreateSelmapCursor(s8 i, s8 a);
void AirRideSelect_SetSelmapSelcursorPort(s8 a);
void AirRideSelect_DeselectSelmapCursor(s8 i);
void TopRideSelect_CreateSelmap2dRaceTimeText(s8 a, s8 b, s8 c, s8 e);
void TopRideSelect_CreateSelmap2dLapTimeText(s8 a, s8 b, s8 c);
void TopRideSelect_CreateSelmapCursorm2d(s8 a, s8 b);
void TopRideSelect_SetSelmapSelcursorm2dPort(s8 a);
void TopRideSelect_DeselectSelmapCursorm2d(s8 i);
void CSS_airRide_SetSelplyBoardKind(s8 i, s8 a, s8 b);
void CSS_airRide_ActivateSelplyCursor0(s8 idx);
void CSS_airRide_SetSelplyCursor0Translucent(s8 i, s8 on);
void CSS_airRide_GXLinkSelplyCursor0After(s8 i, s8 j);
void CSS_airRide_SetSelplyBoardCursors(s8 i, s8* src, s8 n);
void CSS_airRide_SetSelplyCursor0Pos(s8 idx, s8 val);
void CSS_airRide_SetSelplyCursor0Kind(s8 idx, s8 val);
void CSS_airRide_SetSelplyCursor0Color(s8 idx, s8 val);
void CSS_airRide_DeactivateSelplyCursor0(s8 idx);
void CSS_airRide_CreateSelplySicon(s8 a, s8 idx);
void CSS_airRide_SetSelplyIposIconNum(s8 val);
void CSS_airRide_SetSelplySiconSlots(s8 idx, s8* order, s8 count);
void CSS_airRide_SetSelplySicon2Kind(s8 idx, s8 a, s8 val);
void CSS_airRide_SetSelplySicon2Color(s8 idx, s8 val);
void CSS_airRide_HideSelplySicon2(s8 idx);
void CSS_airRide_SetSelplyHandiLevel(s8 a, s8 b, s8 n);
void CSS_airRide_RaiseSelplyHandiLevel(s8 a, s8 b, s8 n);
void CSS_airRide_HideSelplyHandi(s8 a, s8 b);
void CSS_airRide_CreateSelplyHnum(s8 a, s8 b, s8 c);
void CSS_airRide_DestroySelplyHnum(s8 a, s8 b);
void CSS_airRide_ShowSelplyCursor1(s8 idx);
void CSS_airRide_SetSelplyCursor1Color(s8 idx, s8 val);
void fn_CSS_airRide_ShiftSelplyCursor1(s8 idx, s8 unused, s8 a, s8 b);
void CSS_airRide_GXLinkSelplyCursor1Before(s8 a, s8 b);
void CSS_airRide_GXLinkSelplyCursor1After(s8 a, s8 b);
void fn_CSS_airRide_RaiseSelplyCursor1(s8 idx);
void fn_CSS_airRide_LowerSelplyCursor1(s8 idx);
void CSS_airRide_HideSelplyCursor1(s8 idx);
void CSS_airRide_SetSelplyCursor3Bar(s8 idx, s8 val);
void CSS_airRide_ShowSelplyCursor3Prev(s8 idx);
void CSS_airRide_HideSelplyCursor3Prev(s8 idx);
void CSS_airRide_ShowSelplyCursor3Next(s8 idx);
void CSS_airRide_HideSelplyCursor3Next(s8 idx);
void CSS_airRide_DestroySelplyCursor3(s8 idx);
void CSS_airRide_SetSelplyCursor5Color(s8 a, s8 b);
void CSS_airRide_GXLinkSelplyCursor5After(s8 a, s8 b);
void CSS_airRide_HideSelplyCursor5(s8 a);
void CSS_airRide_CreateSelplyPstart(s8 a);
void CSS_airRide_DestroySelplyEntry(s8 a);
void fn_CSS_airRide_StartSelplyCursor6(s8 a);
void CSS_airRide_ShowSelplyCursor6(s8 a);
void CSS_airRide_SetSelplyCursor6Color(s8 a, s8 b);
void CSS_airRide_SetSelplyCursor6Pos(s8 a, s8 b, s8 c);
void CSS_airRide_GXLinkSelplyCursor6Before(s8 a, s8 b);
void CSS_airRide_GXLinkSelplyCursor6After(s8 a, s8 b);
void CSS_airRide_HideSelplyCursor6(s8 a);
void CSS_airRide_CreateSelplyAbtn(s8 a, s8 b);
void CSS_airRide_SetSelplyAbtnKind(s8 a, s8 b);
void CSS_airRide_DestroySelplyAbtn(s8 a);
void CSS_topRide_SetSelplyScorem2dVisible(s32 a, s8 b, s8 c);
void CSS_topRide_ShowSelplyCursor0m2d(s8 a);
void CSS_topRide_HideSelplyCursor0m2d(s8 a);
void CSS_topRide_GXLinkSelplyCursor0m2dBefore(s8 a, s8 b);
void CSS_topRide_GXLinkSelplyCursor0m2dAfter(s8 a, s8 b);
void fn_CSS_topRide_MoveSelplyCursor0m2d(s8 a, s8 b, s8 c);
void fn_CSS_topRide_SetSelplyCursor0m2dPanel(s8 a, s8 b);
void CSS_topRide_SetSelplyCursor0m2dColor(s8 a, s8 b);
void CSS_topRide_SetSelplyBoardm2dKind(s8 i, s8 a, s8 b);
void fn_CSS_topRide_SkipSelplyWinm2dOpening(s8 i);
void CSS_topRide_OpenSelplyWinm2d(s8 i);
void CSS_topRide_CloseSelplyWinm2d(s8 i);
s32 CSS_topRide_IsSelplyWinm2dOpening(s8 i);
void CSS_topRide_OpenSelplyWin2m2d(s8 i);
void CSS_topRide_CloseSelplyWin2m2d(s8 i);
void CSS_topRide_SetSelplyPmarkm2dKind(s8 i, s8 a, s8 b);
void CSS_topRide_SetSelplyPmark2m2dKind(s8 i, s8 a, s8 b);
void CSS_topRide_SetSelplyStartypem2dKind(s8 i, s8 v);
void fn_CSS_topRide_StartSelplyStartypem2d(s8 i, s8 v);
void fn_CSS_topRide_SkipSelplyStartypem2d(s8 i, s8 v);
void CSS_topRide_SetSelplyCursor1m2dPanelRow(s8 i, s8 v);
void CSS_topRide_ShowSelplyCursor1m2dPrev(s8 i);
void CSS_topRide_HideSelplyCursor1m2dPrev(s8 i);
void CSS_topRide_ShowSelplyCursor1m2dNext(s8 i);
void CSS_topRide_HideSelplyCursor1m2dNext(s8 i);
void CSS_topRide_SetSelplyHandim2dLevel(s8 i, s8 a, s8 c);
void CSS_topRide_RaiseSelplyHandim2dLevel(s8 i, s8 a, s8 c);
void fn_CSS_topRide_StartSelplyEntrym2dIntro(s8 i);
void CSS_topRide_CreateSelplyAbtnm2d(s8 i, s8 a);
void CSS_topRide_DestroySelplyAbtnm2d(s8 i);
void CitySelect_SetSelplyBoardCtCursors(s8 idx, s8* src, s8 n);
void CitySelect_SetSelplyBoardCtKind(s8 idx, s8 a, s8 b);
void CitySelect_ActivateSelplyCursor0Ct(s8 idx);
void CitySelect_SetSelplyCursor0CtTranslucent(s8 i, s8 on);
void CitySelect_GXLinkSelplyCursor0CtAfter(s8 a, s8 b);
void CitySelect_SetSelplyCursor0CtPos(s8 i, s8 mode);
void CitySelect_SetSelplyCursor0CtKind(s8 i, s8 mode);
void CitySelect_SetSelplyCursor0CtColor(s8 idx, s8 val);
void CitySelect_DeactivateSelplyCursor0Ct(s8 idx);
void CitySelect_CreateSelplySiconCt(s8 a, s8 idx);
void CitySelect_SetSelplyIposCtIconNum(s8 v);
void CitySelect_SetSelplySiconCtSlots(s8 idx, s8* c, s8 n);
void CitySelect_SetSelplySicon2CtKind(s8 idx, s8 t, s8 v);
void CitySelect_SetSelplySicon2CtColor(s8 idx, s8 v);
void CitySelect_HideSelplySicon2Ct(s8 idx);
void CitySelect_SetSelplyHandiCtLevel(s8 a, s8 b, s8 n);
void CitySelect_RaiseSelplyHandiCtLevel(s8 a, s8 b, s8 n);
void CitySelect_HideSelplyHandiCt(s8 a, s8 b);
void CitySelect_CreateSelplyHnumCt(s8 a, s8 b, s8 c);
void CitySelect_DestroySelplyHnumCt(s8 a, s8 b);
void CitySelect_ShowSelplyCursor1Ct(s8 idx);
void CitySelect_SetSelplyCursor1CtColor(s8 idx, s8 v);
void CitySelect_SetSelplyCursor1CtPosBar(s8 a, s8 b, s8 c); /* the definer's form (mnlib.c) */
void fn_CitySelect_ShiftSelplyCursor1Ct(s8 idx, s8 unused, s8 a, s8 b);
void CitySelect_GXLinkSelplyCursor1CtBefore(s8 a, s8 b);
void CitySelect_GXLinkSelplyCursor1CtAfter(s8 a, s8 b);
void fn_CitySelect_RaiseSelplyCursor1Ct(s8 idx);
void fn_CitySelect_LowerSelplyCursor1Ct(s8 idx);
void CitySelect_HideSelplyCursor1Ct(s8 idx);
void CitySelect_SetSelplyCursor3CtBar(s8 idx, s8 v);
void CitySelect_ShowSelplyCursor3CtPrev(s8 idx);
void CitySelect_HideSelplyCursor3CtPrev(s8 idx);
void CitySelect_ShowSelplyCursor3CtNext(s8 idx);
void CitySelect_HideSelplyCursor3CtNext(s8 idx);
void CitySelect_DestroySelplyCursor3Ct(s8 i);
void CitySelect_SetSelplyCursor5CtColor(s8 idx, s8 val);
void CitySelect_GXLinkSelplyCursor5CtAfter(s8 a, s8 b);
void CitySelect_HideSelplyCursor5Ct(s8 idx);
void CitySelect_DestroySelplyEntryCt(s8 i);
void fn_CitySelect_StartSelplyCursor6Ct(s8 i);
void CitySelect_ShowSelplyCursor6Ct(s8 i);
void CitySelect_SetSelplyCursor6CtColor(s8 i, s8 v);
void CitySelect_SetSelplyCursor6CtPos(s8 i, s8 side, s8 mode);
void CitySelect_GXLinkSelplyCursor6CtBefore(s8 a, s8 b);
void CitySelect_GXLinkSelplyCursor6CtAfter(s8 a, s8 b);
void CitySelect_HideSelplyCursor6Ct(s8 i);
void CitySelect_CreateSelplyAbtnCt(s8 idx, s8 v);
void CitySelect_SetSelplyAbtnCtKind(s8 idx, s8 v);
void CitySelect_DestroySelplyAbtnCt(s8 i);
void StadiumSelect_SetSelstadiumWindowKind(s8 idx);
void fn_StadiumSelect_InitSelstadiumCursorRow(s8 idx);
void StadiumSelect_SetSelstadiumCursorRow(s8 idx);
void AirRideResult_SetResultMapCourse(s8 x);
void AirRideResult_SetResultBoardTime(s8 a, s8 b, s8 c, s8 e, s8 f);
void AirRideResult_SetResultBoardDist(f32 v, s8 e, s8 f);
void AirRideResult_SetResultAllrankTime(s8 i, s8 a, s8 b, s8 c, s8 e);
void AirRideResult_SetResultAllrankDist(s8 i, s8 e, f32 f);
void AirRideResult_SetResultMap2Course(s8 n);
void fn_AirRideResult_ReopenResultBoard2(s8 i);
void fn_AirRideResult_CloseResultBoard2(s8 i);
void AirRideResult_SetResultBoard2Time(s8 i, s8 a, s8 b, s8 c, s8 e, s8 f);
void AirRideResult_SetResultBoard2Dist(s8 i, f32 g, s8 e, s8 f);
void AirRideResult_SetResultBoard2Retired(s8 i);
void AirRideResult_CreateResultReady2(s8 i);
void AirRideResult_DestroyResultReady2(s8 i);
void AirRideResult_SetResultAllrank2Time(s8 i, s8 a, s8 b, s8 c, s8 e);
void AirRideResult_SetResultAllrank2Dist(s8 i, s8 e, f32 f);
void AirRideResult_SetResultMap4Course(s8 v);
void fn_AirRideResult_ReopenResult4Board(s8 i);
void fn_AirRideResult_CloseResult4Board(s8 i);
void AirRideResult_SetResult4BoardTime(s8 i, s8 a, s8 b, s8 c, s8 d, s8 e);
void AirRideResult_SetResult4BoardDist(s8 i, f32 f, s8 d, s8 e);
void AirRideResult_SetResult4BoardRetired(s8 i);
void AirRideResult_SetResult4BoardNa(s8 i);
void AirRideResult_CreateResultReady4(s8 i);
void AirRideResult_DestroyResultReady4(s8 i);
void TopRideResult_SetResultMapm2dCourse(s8 i);
void TopRideResult_SetResultBoardm2dKind(s8 i, s8 kind, s8 n);
void TopRideResult_SetResultBoardm2dTime(s8 i, s8 a, s8 b, s8 c);
void TopRideResult_SetResultBoardm2dWinCount(s8 i, s8 v);
void fn_TopRideResult_ReopenResultBoardm2d(s8 i);
void fn_TopRideResult_SkipResultBoardm2dIntro(s8 i);
void fn_TopRideResult_CloseResultBoardm2d(s8 i);
void ResultScreen_SetResultTitleCtStadium(s8 i);
void ResultScreen_SetResultBoardCtKind(s8 x);
void ResultScreen_SetResultBoardCtValue(s32 a, f32 f);
void ResultScreen_SetResultBoardCtTime(s8 a, s8 b, s8 c);
void ResultScreen_SetResultBoardCtWinCount(s8 x);
void ResultScreen_SetResultBoard2CtKind(s8 x);
void ResultScreen_SetResultBoard2CtValue(s8 i, s32 a, f32 f);
void ResultScreen_SetResultBoard2CtTime(s8 i, s8 a, s8 b, s8 c);
void ResultScreen_SetResultBoard2CtWinCount(s8 i, s8 b);
void fn_ResultScreen_ReopenResultBoard2Ct(s8 idx);
void fn_ResultScreen_SkipOneResultBoard2CtIntro(s8 idx);
void fn_ResultScreen_CloseResultBoard2Ct(s8 idx);
void ResultScreen_SetResultBoard4CtKind(s8 x);
void ResultScreen_SetResultBoard4CtValue(s8 i, s32 a, f32 f);
void ResultScreen_SetResultBoard4CtTime(s8 i, s8 a, s8 b, s8 c);
void ResultScreen_SetResultBoard4CtWinCount(s8 i, s8 b);
void fn_ResultScreen_ReopenResultBoard4Ct(s8 idx);
void fn_ResultScreen_SkipOneResultBoard4CtIntro(s8 idx);
void fn_ResultScreen_CloseResultBoard4Ct(s8 idx);
void ResultScreen_CreateResultWinnerCt(s8 i, s8 mode);
void ResultScreen_SkipResultWinnerCtIntro(s8 i);
void ResultScreen_DestroyResultWinnerCt(s8 i);
void ResultScreen_CreateResultReadyCt(s8 a, s8 b);
void ResultScreen_DestroyResultReadyCt(s8 i);
void ResultScreen_SetResultAllrankCtKind(s8 i, s8 v);
void ResultScreen_SetResultAllrankCtValue(s8 i, s32 p, f32 v);
void ResultScreen_SetResultAllrankCtTime(s8 i, s8 a, s8 b, s8 c);
void ResultScreen_SetResultAllrankCtBlank(s8 i);
void mnSetLoadingStadiumDescription(s8 a);

/* the rest of mnlib.c's functions (0x80131318..0x80139314) that other files (or the TU itself, ahead of the definition) declare */
void mnPreloadMenuFile(s32 kind);
void mnPreloadMenuFiles(void);
void mnDestroyLoadingCObj(void);
void mnEnableDraw(void);
void mnDisableDraw(void);
s32 mnIsDrawEnabled(void); /* mnLoadingCameraGX / mnCObjThink use the full register */
void mnInitGlobal(void);
void mnFreeGlobal(void);
void MainMenu_Init(void);
void mnCreateMainMenu(void);
void mnInitMainMenuSis(void);
void MainMenu_UpdateModeMenu(s8 a, s8 b, s8 c, s8 d);
void MainMenu_SelectCursor(s8 a, s8 b, s8 c);
void MainMenu_ReturnToModeMenu(s8 a);
void MainMenu_SelectOption(s8 a, s8 b, s8 c, s8 d);
void MainMenu_SelectOptionNoMark(s8 a, s8 b, s8 c);
void MainMenu_EnterSubmenu(s8 a, s8 b, s8 c);
void MainMenu_LeaveSubmenu(s8 a, s8 b, s8 c);
void MainMenu_InitOpmov(s8 a, s8 b, s8 c, s8 d, s8 e, s8 f);
void MainMenu_EnterOpmov(s8 a, s8 b, s8 c, s8 d, s8 e);
void MainMenu_UpdateOpmovCursor(s8 a, s8 b);
void MainMenu_LeaveOpmov(s8 a, s8 b);
void MainMenu_InitOpdel(s8 a, s8 b, s8 c, s8 d, s8 e);
void MainMenu_EnterOpdel(s8 a, s8 b, s8 c, s8 d);
void MainMenu_UpdateOpdelCursor(s8 a, s8 b);
void MainMenu_LeaveOpdel(s8 a, s8 b);
void MainMenu_LeaveOprum(s8 a, s8 b);
void MainMenu_InitOpsnd(s8 a, s8 b, s16 c, s8 d, s8 e);
void MainMenu_SetOpsndValues(s8 a, f32 b, s16 c);
void MainMenu_LeaveOpsnd(s8 a, s8 b);
void MainMenu_InitModeMenu(s8 a, s8 b);
void MainMenu_ModeInit(s8 a, s8 b, s8 c);
void MainMenu_InitSubmenu(s8 a, s8 b, s8 c, s8 d);
void MainMenu_DestroyOpdelwin(void);
void MainMenu_InitOprum(s8 a, s8 b, s8 c, s8 d);
void MainMenu_UpdateOpsndCursor(s8 a, s16 b);
void MainMenu_EnterOpsnd(s8 a, s8 b, s8 c, s16 d);
void MainMenu_SelectOpsndRow(s8 a);
void MainMenu_DeselectOpsndRow(s8 a);
void MainMenu_SetOpsndSoundMode(s8 a, s16 b);
void MainMenu_SetOpsndcursor2Balance(f32 a);
void MainMenu_SetOpsndSong(s16 a, s16 b);
void mnExitMainMenu(void);
void mnInitSelrule(void);
void mnInitTopRideSelrule(void);
void mnInitSelruleCt(void);
void mnCreateSelrule(void);
void mnInitSelruleSis(void);
void mnCreateSelruleItem(s8 a, s8 b, s8 c, s8 d);
void fn_Settings_SetSelruleNumValue(s8 value, s8 digit);
void StadiumSelect_InitSelstadiumWindowKind(s8 idx);
void fn_Settings_SelectSelruleNum(void);
void fn_Settings_DeselectSelruleNum(void);
void CitySettings_SelectSelruleStadium(void);
void CitySettings_DeselectSelruleStadium(void);
void mnShowCursor(void);
void mnHideCursor(void);
void fn_Settings_ShowSelruleCursorPrimary(void);
void fn_Settings_HideSelruleCursorPrimary(void);
void fn_Settings_ShowSelruleCursorSecondary(void);
void fn_Settings_HideSelruleCursorSecondary(void);
void AirRideSettings_SetDescription(s8 a, s8 b, s8 c);
void TopRideSettings_SetDescription(s8 a);
void CitySettings_SetDescription(s8 a, s8 b, s8 c);
void fn_mnHideSelruleDescription(void);
void mnSelruleGoToSecondPage(void);
void mnSelruleGoToFirstPage(void);
void mnExitSelrule(void);
void mnInitSelmap(void);
void mnCreateSelmap(void);
void mnInitSelmapSis(void);
/* `a2`: u8 in both callers, s8 in the definition; the same for the Top Ride form below. */
void AirRideSelect_CreateSelmapRuleText(s8 rule, s16 num, s8 flag);
void fn_AirRideSelect_DestroySelmapTexts(void);
void AirRideSelect_InitSelmapSelection(s8 a, s8 b, s8 c);
void AirRideSelect_SelectSelmapCursor(s8 a, s8 b);
void mnExitSelmap(void);
void mnInitSelmapm2d(void);
void mnCreateSelmapm2d(void);
void mnInitSelmapm2dSis(void);
void TopRideSelect_CreateSelmap2dRuleText(s16 num, s8 flag);
void fn_TopRideSelect_DestroySelmap2dTexts(void);
void TopRideSelect_InitSelmapSelection(s8 a, s8 b, s8 c);
void TopRideSelect_SelectSelmapCursorm2d(s8 a, s8 b);
void mnExitSelmapm2d(void);
void mnInitSelply(void);
void AirRideSelect_CreateAllPlayers(void);
void AirRideSelect_CreateFreePlayer(s8 idx);
void mnInitSelplySis(void);
void CSS_airRide_SetSelplyMode(s8 mode);
void CSS_airRide_CreateSelplyScore(s8 mode, s32 num, s8 flag);
void fn_CSS_airRide_HideSelplyBoardHandicap(void);
void CSS_airRide_DestroySelplyPstart(void);
void CSS_airRide_CreateSelplyEntryNoIntro(s8 a);
void mnExitSelply(void);
void mnInitSelplym2d(void);
void CSS_topRide_CreateSelplyPlayers(void);
void CSS_topRide_CreateSelplySoloPlayer(s8 i);
void mnInitSelplym2dSis(void);
void CSS_topRide_CreateSelplyPstartm2d(void);
void CSS_topRide_DestroySelplyPstartm2d(void);
void CSS_topRide_ShowSelplyStartypem2d(s8 i);
void CSS_topRide_ShowSelplyHandim2d(s8 i);
void mnExitSelplym2d(void);
void CitySelect_Init(void);
void mnLoadLoadingCityArchives(void);
void CitySelect_CreatePlayers(void);
void CitySelect_CreateStadiumPlayers(void);
void CitySelect_CreateFreePlayers(void);
void mnInitSelplyCtSis(void);
void fn_CitySelect_HideSelplyPanelCtChildJobj(void);
void CitySelect_CreateSelplyScoreCt(s8 a, s8 b);
void fn_CitySelect_HideSelplyBoardCtHandicap(void);
void CitySelect_CreateSelplyCursor3Ct(s8 a, s8 c, s8 b); /* the definer's form (mnlib.c) */
void CitySelect_CreateSelplyPstartCt(void);
void CitySelect_DestroySelplyPstartCt(void);
void CitySelect_CreateSelplyEntryCtWithIntro(s8 a);
void CitySelect_CreateSelplyEntryCtNoIntro(s8 a);
void mnExitSelplyCt(void);
/* MnLoading_CreateLeaveAnim (mnlib.c): the ScMenLoading loading screen; idx -> mnCreateLoadingTitle(s8 idx, ..), course -> mnCreateLoadingCourse(s8 x, ..),
 * mode is both callees' mode. The callers pass s8 (no extsb on gmGetTopRideCourse()/gmGetCurrentStageKind()); the definition
 * keeps its s32 form (its own code re-extends s8 params). mnCreateLoadingStadiumInfo: the same for mnCreateLoadingStadiumName/mnCreateLoadingStadiumCourseModel. */
void MnLoading_CreateLeaveAnim(s8 idx, s8 course, s8 mode);
void mnCreateLoadingStadiumInfo(s8 a, s8 b);
void mnInitSelstadium(void);
void mnCreateSelstadium(void);
void mnInitSelstadiumSis(void);
void StadiumSelect_HideSelstadium(void);
void mnExitSelstadium(void);
void mnCreateResultFog(void);
void mnRequestResultEffect(void);
void mnCreateResultm2dFog(void);
void mnRequestResultm2dEffect(void);
void mnCreateResultCtFog(void);
void mnRequestResultCtEffect(void);
void mnInitResult(void);
void mnCreateResult(void);
void mnInitResultSis(void);
void AirRideResult_SkipResultIntro(void);
void AirRideResult_CreateResultPlayer(s8 port, s8 color, s8 rank, s8 ckind, s8 rider_kind);
void fn_AirRideResult_StartResultBoardIntro(void);
void fn_AirRideResult_ReopenResultBoard(void);
void fn_AirRideResult_SkipResultBoardIntro(u8);
void fn_AirRideResult_CloseResultBoard(void);
void AirRideResult_SetResultBoardRetired(void);
void AirRideResult_CreateResultReady(void);
void AirRideResult_DestroyResultReady(void);
void AirRideResult_CreateResultAllrankRow(s8 slot, s8 a1, s8 color, s8 ckind, s8 rider_kind, s8 rank);
void mnExitResult(void);
void mnInitResult2(void);
void mnCreateResult2(void);
void mnInitResult2Sis(void);
void AirRideResult_SkipResult2Intro(void);
void AirRideResult_CreateResult2Player(s8 slot, s8 port, s8 color, s8 rank, s8 ckind, s8 rider_kind);
void fn_AirRideResult_StartResultBoard2Intro(void);
void fn_AirRideResult_SkipResultBoard2Intro(s8 i);
void AirRideResult_CreateResultAllrank2Row(s8 slot, s8 a1, s8 color, s8 ckind, s8 rider_kind, s8 rank);
void mnExitResult2(void);
void mnInitResult4(void);
void mnCreateResult4(void);
void mnInitResult4Sis(void);
void AirRideResult_SkipResult4Intro(void);
void AirRideResult_CreateResult4Player(s8 slot, s8 a1, s8 color, s8 rank, s8 ckind, s8 rider_kind);
void mnCreateResult4Cpu(s8 slot, s8 a1, s8 color, s8 rank, s8 ckind, s8 rider_kind);
void fn_AirRideResult_StartResult4BoardIntro(void);
void fn_AirRideResult_SkipResult4BoardIntro(s8 a);
void mnExitResult4(void);
void mnInitResultm2d(void);
void mnCreateResultm2d(void);
void mnInitResultm2dSis(void);
void TopRideResult_SkipResultm2dIntro(void);
void TopRideResult_CreateResultRankm2d(s8 a, s8 b);
void fn_TopRideResult_StartResultBoardm2dIntro(void);
void mnExitResultm2d(void);
void mnInitResultCt(void);
void ResultScreen_CreateResultBoardCt(void);
void ResultScreen_Create(void);
void ResultScreen_CreateResultBoard4Ct(void);
void mnInitResultCtSis(void);
void ResultScreen_CreateResultPlayerCt(s8 a, s8 b, s8 c, s8 d, s8 e, s8 f);
void ResultScreen_SkipResultBoardCtIntro(void);
void ResultScreen_SetResultBoardCtPlayerColor(s8 a, s8 b);
void ResultScreen_SetResultBoardCtRetired(void);
void fn_ResultScreen_StartResultBoardCtIntro(void);
void fn_ResultScreen_ReopenResultBoardCt(void);
void fn_ResultScreen_SkipOneResultBoardCtIntro(void);
void fn_ResultScreen_CloseResultBoardCt(void);
void ResultScreen_SkipResultBoard2CtIntro(void);
void ResultScreen_SetResultBoard2CtPlayerColor(s8 a, s8 b, s8 c);
void ResultScreen_SetResultBoard2CtRetired(s8 a);
void fn_ResultScreen_StartResultBoard2CtIntro(void);
void ResultScreen_SkipResultBoard4CtIntro(void);
void ResultScreen_SetResultBoard4CtPlayerColor(s8 a, s8 b, s8 c);
void ResultScreen_SetResultBoard4CtCpu(s8 a);
void ResultScreen_SetResultBoard4CtRetired(s8 a);
void ResultScreen_SetResultBoard4CtNa(s8 a);
void fn_ResultScreen_StartResultBoard4CtIntro(void);
void mnExitResultCt(void);
void mnInitLoadingStadium(void);
void mnLoadLoadingScene(s8 idx, s8 mode);
void mnCreateLoadingStadiumCourse(s8 kind, s8 mode);
void mnSkipLoadingStadiumIntro(void);
void mnInitLoadingStadiumSis(void);
void mnExitLoadingStadium(void);
void TitleScreen_Init(void);
void TitleScreen_Create(void);
void mnExitTitle(void);
void mnInitRadarct(void);
void mnCreateRadarct(void);
void MnRadar_CreateRadarctLoading(void);
void MnRadar_StartLeave(void);
void mnExitRadarct(void);
void mnInitLoading(void);
void mnExitLoading(void);
void mnInitClearchecker(void);
void mnExitClearchecker(void);
void mnInitDialogue(void);
void mnCreateDialogue(void);
void mnInitDialogueSis(void);
void mnExitDialogue(void);
void mnInitProgressive(void);
void mnInitProgressiveSis(void);
void mnCreateProgressive(void);
void mnExitProgressive(void);
void mnInitLan(void);
void mnCreateLan(void);
void mnInitLanSis(void);
void mnExitLan(void);
void mnInitSboard(void);

void ResultScreen_CreateResultAllrankCtRow(s8 row, s8 a1, s8 color, s8 ckind, s8 rider_kind, s8 rank);

void CSS_topRide_SetSelplyPlayer(s8 i, s8 v, s8 a, s8 b, s8 c, s8 d);
void CSS_topRide_ShowSelplySoloPlayer(s8 i);
void CSS_topRide_HideSelplySoloPlayer(s8 i);
void CSS_topRide_ShowSelplySoloWinItems(s8 i);
void CSS_topRide_HideSelplySoloWinItems(s8 i);

/* the pass-through wrappers below and
 * CSS_airRide_SetSelplyBoardKind/CSS_airRide_SetSelplyCursor0Color/CSS_airRide_SetSelplySicon2Kind/CSS_airRide_SetSelplySicon2Color,
 * CSS_airRide_SetSelplyCursor1Color/CSS_airRide_SetSelplyCursor1PosBar/CSS_airRide_SetSelplyCursor1PosIcon/CSS_airRide_CreateSelplyCursor3/CSS_airRide_ShowSelplyCursor5/CSS_airRide_SetSelplyCursor5Color/mnOpenSelplyWin/CSS_airRide_SetSelplyCursor6Color
 * take the air ride CSS callers' forms (u8 colour and icon kinds, s8 indices: 6 of 7 callers' local prototypes agree);
 * a pass-through compiles alike either way. */
void CSS_airRide_SetSelplyCursor1PosBar(s8 a, s8 b, s8 c);
void CSS_airRide_SetSelplyCursor1PosIcon(s8 a, s8 b, s8 c);
void CSS_airRide_CreateSelplyCursor3(s8 a, s8 b, s8 c);
void CSS_airRide_ShowSelplyCursor5(s8 a, s8 b, s8 c);
void mnOpenSelplyWin(s8 a, s8 b, s8 c);
void CSS_airRide_CreateSelplyEntryWithIntro(s8 a);
void mnCloseSelplyWin(s8 a);
void CitySelect_SetSelplyCursor1CtPosIcon(s8 a, s8 b, s8 c);
void CitySelect_ShowSelplyCursor5Ct(s8 a, s8 b, s8 c);
void mnOpenSelplyWinCt(s8 a, s8 b, s8 c);
BOOL CSS_topRide_IsSelplyWin2m2dOpening(s8 i);
void StadiumSelect_GetSelstadiumPosPos(s8 idx, Vec3* out);

void CSS_topRide_SetSelplySoloPlayer(s8 i, s8 v, s8 u2, s8 d);
void StadiumSelect_InitSelstadiumRows(s8* a, s8* b, s32 mask, f32 f);
void StadiumSelect_InitSelstadiumRecordIcons(s8 a, s8 b, s8 c);
void StadiumSelect_SetSelstadiumRecordIcons(s8 a, s8 b, s8 c);
void StadiumSelect_CreateSelstadiumRecordText(s8 kind, f32 f, s32 time, s32 val);
void CSS_topRide_ShowSelplyPlayer(s8 i);
void CSS_topRide_HideSelplyPlayer(s8 i);
void CSS_topRide_ShowSelplyWinItems(s8 i);
void CSS_topRide_HideSelplyWinItems(s8 i);
void mnCloseSelplyWinCt(s8 a);
void StadiumSelect_SetSelstadiumRows(s8* a, s8* b, s32 c, f32 f);

#ifdef __cplusplus
extern "C" {
#endif
void mnClearPreloadMenuFiles(void);
#ifdef __cplusplus
}
#endif

#endif
