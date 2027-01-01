#include "types.h"
#include "sysdolphin/baselib/gobjtypes.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/debug.h"
#include "sysdolphin/baselib/random.h"
#include "sysdolphin/baselib/gobj.h"
#include "game/greventgenerator.h"
#include "game/grlib.h"
#include "game/lbaudio.h"
#include "game/gmglobal.h"
#include "game/grglobal.h"
#include "game/grcommon.h"
#include "game/ifwork.h"
#include "game/cpdata.h"

void CityEvent_FreeUserData(void* p)
{
    HSD_Free(p);
}

#define GM_OWN_STADIUM_GROUP_PROTO /* the event choice passes an argument (game/gmglobal.h) */

static struct HSD_GObj* stc_eventCheck_gobj; /* the event GObj; its user_data is the EvState */

extern char String__greventgenerator_c[];

extern char String__gep_data_param_prev_kind_num_Gr_EventGene_PrevKind_Num[];

void CityEvent_Init(GrGlobal* gp)
{
    EvDesc* desc = CityTrial_GetEventParam(gp);
    EvState* gep;
    EvRoot* root;
    u32 i;

    if (desc != NULL) {
        stc_eventCheck_gobj = GObj_Create(0xB, 2, 0);
        gep = HSD_Alloc(sizeof(EvState));
        GObj_InitUserData(stc_eventCheck_gobj, 0xB, CityEvent_FreeUserData, gep);
        gep->data = desc;
        gep->state = 0;
        gep->idx = -1;
        gep->var_frames = 0;
        gep->timer = 0;
        if (gep->data->param->prev_kind_num > 10) {
            __assert(String__greventgenerator_c, 0x49, String__gep_data_param_prev_kind_num_Gr_EventGene_PrevKind_Num);
        }
        gep->histCount = 0;
        for (i = 0; i < 16; i++) {
            gep->use_count[i] = 0;
        }
        gep->reserve_kind_num = 0;
        root = gep->data->param;
        gep->next = root->minTime + HSD_Randi(root->maxTime - root->minTime + 1);
    } else {
        stc_eventCheck_gobj = NULL;
    }
}

void CityEvent_AddThinkProc(void)
{
    if (stc_eventCheck_gobj != NULL) {
        HSD_GObj_SetupProc(stc_eventCheck_gobj, CityEvent_Think, 0);
    }
}

/* greventgenerator.c: the event generator (CityEvent_Think's GObj user data; member names from its asserts). */

extern void (*CityEvent_StateTable[])(EvState*);

EvFuncs CityEvent_FuncTable[16] = { (void*)grEventDynaBlade_Start, (void*)grEventDynaBlade_Active, (void*)grEventDynaBlade_Update, (void*)grEventDynaBlade_End, 0, (void*)grEventTac_Start, (void*)grEventTac_Active, (void*)grEventTac_Update, (void*)grEventTac_End, 0, (void*)grEventMeteor_Start, (void*)grEventMeteor_Active, (void*)grEventMeteor_Update, (void*)grEventMeteor_End, 0, (void*)grEventRock_Start, (void*)grEventRock_Active, 0, (void*)grEventRock_End, 0, (void*)grEventRunAmok_Start, (void*)grEventRunAmok_Active, (void*)grEventRunAmok_Update, (void*)grEventRunAmok_End, 0, (void*)grEventRestorationArea_Start, 0, 0, 0, 0, (void*)grEventStationFire_Start, (void*)grEventStationFire_Active, 0, 0, 0, (void*)grEventSameItems_Start, (void*)grEventSameItems_Active, 0, 0, 0, (void*)grEventLighthouse_Start, (void*)grEventLighthouse_Active, 0, 0, 0, (void*)grEventSecretChamber_Start, (void*)grEventSecretChamber_Active, 0, 0, 0, 0, 0, 0, 0, 0, (void*)grEventFormation_Start, (void*)grEventFormation_Active, (void*)grEventFormation_Update, (void*)grEventFormation_End, (void*)grEventFormation_Check, (void*)grEventUFO_Start, (void*)grEventUFO_Active, 0, 0, 0, (void*)grEventRubberyItems_Start, (void*)grEventRubberyItems_Active, 0, 0, 0, (void*)grEventDenseFog_Start, (void*)grEventDenseFog_Active, (void*)grEventDenseFog_Update, (void*)grEventDenseFog_End, 0, (void*)grEventFakeItems_Start, (void*)grEventFakeItems_Active, 0, 0, 0 };

char String__greventgenerator_c[0x14] = "greventgenerator.c";

char String__gep_data_param_prev_kind_num_Gr_EventGene_PrevKind_Num[] = "gep->data->param->prev_kind_num <= Gr_EventGene_PrevKind_Num";

/* takes no argument; CityEvent_Decide passes p->data (its load is scheduled for the call), so no prototype was in scope here */
s8 gmGetCurrentStadiumGroup();

static inline s32 pickEvent(EvState* p, s32* chosen, s32* w) {
    s32 i;
    for (i = 0; i < p->reserve_kind_num; i++) {
        if (chosen[p->reserve_kind[i]] == 0) {
            return p->reserve_kind[i];
        }
    }
    return grRollWeightedIndex(w, 16);
}

static void pushQueue(EvState* gep, s32 ev, s32* again, s32* pn) {
    s32 i;
    *pn = gep->reserve_kind_num;
    for (i = 0; i < *pn; i++) {
        if (gep->reserve_kind[i] == ev) {
            *again = 0;
            return;
        }
    }
    if (*pn >= 16) {
        __assert(String__greventgenerator_c, 0x7F, "gep->reserve_kind_num < Gr_EventGene_Reserve_Num");
    }
    gep->reserve_kind[gep->reserve_kind_num++] = ev;
    *again = 0;
}

static inline void removeQueue(EvState* p, s32 ev, s32* pi) {
    for (*pi = 0; *pi < p->reserve_kind_num; (*pi)++) {
        if (p->reserve_kind[*pi] == ev) {
            for (; *pi < p->reserve_kind_num - 1; (*pi)++) {
                p->reserve_kind[*pi] = p->reserve_kind[*pi + 1];
            }
            p->reserve_kind_num--;
            return;
        }
    }
}

static inline EvRoot* getRoot(EvState* p) {
    return p->data->param;
}

static inline EvEntry* getCurrentEntry(EvState* p) { return &p->data->entries[p->idx]; }

static inline s32 __ir2(s32 v) { return v; }

static inline EvRoot* __ir3(EvRoot* v) { return v; }

static inline void boost(EvState* p, s32* ww, s32 kind) {
    s32 i;
    for (i = 0; i < 16; i++) {
        if (kind != p->data->param->infos[i & 0xFFFFFFFF].kind && ww[i] != 0) {
            ww[i] += 30;
        }
    }
}

void CityEvent_Decide(EvState* p) {
    s32 chosen[16];
    EvWeights w;
    s32 i;
    s32 ev;
    EvRoot* root;
    s32 again;
    s32 (*check)(EvState*);
    s32 ok;
    s32 n2;

    chosen[0] = 0;
    root = p->data->param;
    chosen[1] = 0;
    chosen[2] = 0;
    chosen[3] = 0;
    chosen[4] = 0;
    chosen[5] = 0;
    chosen[6] = 0;
    chosen[7] = 0;
    chosen[8] = 0;
    chosen[9] = 0;
    chosen[10] = 0;
    chosen[11] = 0;
    chosen[12] = 0;
    chosen[13] = 0;
    chosen[14] = 0;
    chosen[15] = 0;
    ev = __ir2(gmGetCurrentStadiumGroup(p->data));
    i = ev;
    ok = ev >= 0 && i < Gm_StadiumGroup_Max;
    if (!ok) {
        __assert(String__greventgenerator_c, 0x1B1, "0 <= group && group < Gm_StadiumGroup_Max");
    }
    w = root->weights[ev];
    if (p->histCount != 0) {
        s32 kind = p->data->param->infos[p->hist[0]].kind;
        boost(p, w.w, kind);
        for (i = 0; i < p->histCount; i++) {
            w.w[p->hist[i]] = 0;
        }
    }
    for (i = 0; i < 16; i++) {
        if (p->data->param->infos[i].once != 0 && p->use_count[i] != 0) {
            w.w[i] = 0;
        }
    }
    do {
        ev = pickEvent(p, chosen, w.w);
        if (ev == -1) {
            EvRoot* r = __ir3(p->data->param);
            p->next = r->minTime + HSD_Randi(r->maxTime - r->minTime + 1);
            p->timer = 0;
            return;
        }
        chosen[ev] = 1;
        w.w[ev] = 0;
        check = CityEvent_FuncTable[ev].check;
        if (check != NULL && check(p) == 0) {
            pushQueue(p, ev, &again, &n2);
        } else {
            EvRoot* r = getRoot(p);
            EvEntry* e;
            p->state = 1;
            p->idx = ev;
            p->timer = 0;
            e = getCurrentEntry(p);
            if (p->data->param->infos[p->idx].siren != 0) {
                lbaudio_FadeOutMusic(r->music_fadeout);
                lbaudio_PlaySFXFullVolume(SFX_city_event_siren);
                grStartFogFade(e->fog_entry);
            }
            again = 1;
        }
    } while (again == 0);
    removeQueue(p, ev, &i);
}

static void CityEvent_StateIdle(EvState* p)
{
    EvRoot* root = p->data->param;
    if (gmGetRaceTimeLeft() >= root->startTime && p->timer >= p->next) {
        root = p->data->param;
        if (HSD_Randi(root->chanceA + root->chanceB) >= root->chanceA) {
            root = p->data->param;
            p->next = root->minTime + HSD_Randi(root->maxTime - root->minTime + 1);
            p->timer = 0;
        } else {
            CityEvent_Decide(p);
        }
    }
}

static inline void pushHist(EvState* p, s32 ev)
{
    s32 i;
    s32 num = p->data->param->prev_kind_num;
    if (p->histCount >= num) {
        p->histCount = num - 1;
    }
    for (i = p->histCount; i > 0; i--) {
        p->hist[i] = p->hist[i - 1];
    }
    p->hist[0] = ev;
    p->histCount++;
}

static void CityEvent_StateStarting(EvState* p)
{
    EvRoot* root;
    s32 idx;
    s32 num;
    s32 i;
    EvEntry* e;
    EvInfo* info;
    void (*cb)(EvState*);

    if (p->timer >= (root = p->data->param)->delay) {
        p->state = 2;
        p->timer = 0;
        pushHist(p, p->idx);
        p->use_count[p->idx]++;
        e = &p->data->entries[p->idx];
        info = &p->data->param->infos[p->idx];
        if (info->siren) {
            lbaudio_PlaySecondaryBGMFile(e->bgm);
        }
        cpCheerEventStart(p->idx);
        Game_CreateEventCt(p->idx, root->text_time);
        cb = CityEvent_FuncTable[p->idx].start;
        if (cb != NULL) {
            cb(p);
        }
    }
}

static void CityEvent_StateActive(EvState* p)
{
    void (*cb)(EvState*) = CityEvent_FuncTable[p->idx].active;
    if (cb != NULL) {
        cb(p);
    } else {
        CityEvent_EnterFinishState(p);
    }
}

static void CityEvent_StateFinish(EvState* p)
{
    EvRoot* root;
    void (*cb)(EvState*);
    void (*cb2)(EvState*);
    EvInfo* info;

    root = p->data->param;
    cb = CityEvent_FuncTable[p->idx].update;
    if (cb != NULL) {
        cb(p);
    }
    if (p->timer >= root->duration) {
        cb2 = CityEvent_FuncTable[p->idx].end;
        if (cb2 != NULL) {
            cb2(p);
        }
        info = &p->data->param->infos[p->idx];
        if (info->siren) {
            lbaudio_StopSecondaryBGM();
        }
        root = p->data->param;
        p->next = root->minTime + HSD_Randi(root->maxTime - root->minTime + 1);
        p->state = 0;
        p->idx = -1;
        p->timer = 0;
    }
}

void CityEvent_Think(HSD_GObj* gobj)
{
    EvState* p = gobj->user_data;
    p->var_frames++;
    p->timer++;
    CityEvent_StateTable[p->state](p);
}

void CityEvent_EnterFinishState(EvState* p)
{
    EvRoot* root = p->data->param;
    EvInfo* e;
    p->state = 3;
    p->timer = 0;
    e = &p->data->param->infos[p->idx];
    if (e->siren) {
        lbaudio_CrossfadeToPrimaryBGM(root->duration);
        grStartDefaultFogFade();
    }
}

s32 CityEvent_GetStateElapsedFrames(EvState* p)
{
    return p->timer;
}

s32 CityEvent_GetCurrentKeyFrame(EvState* p)
{
    EvInfo* e = &p->data->param->infos[p->idx];
    return e->key_frame;
}

s32 CityEvent_GetCurrentEventposStart(EvState* p)
{
    EvEntry* e = &p->data->entries[p->idx];
    return e->eventpos_start;
}

s32 CityEvent_GetCurrentEventposCount(EvState* p)
{
    EvEntry* e = &p->data->entries[p->idx];
    return e->eventpos_num;
}

s32 CityEvent_GetEventposStartForKind(EvDesc** p, s32 i)
{
    EvEntry* e = &(*p)->entries[i];
    return e->eventpos_start;
}

void* CityEvent_GetCurrentParam(EvState* p)
{
    EvEntry* e = &p->data->entries[p->idx];
    return e->param;
}

void* CityEvent_GetParamForKind(EvDesc** p, s32 i)
{
    EvEntry* e = &(*p)->entries[i];
    return e->param;
}

HSD_GObj* CityEvent_GetGObj(void)
{
    return stc_eventCheck_gobj;
}

void (*CityEvent_StateTable[5])(EvState*) = {CityEvent_StateIdle, CityEvent_StateStarting, CityEvent_StateActive, CityEvent_StateFinish, NULL};

static inline void startEv(EvState* st, s32 ev, EvRoot* rt)
{
    EvEntry* e;
    st->state = 1;
    st->idx = ev;
    st->timer = 0;
    e = &st->data->entries[st->idx];
    if (*((u8*)st->data->param->infos + st->idx * 12 + 9) != 0) {
        lbaudio_FadeOutMusic(rt->music_fadeout);
        lbaudio_PlaySFXFullVolume(SFX_city_event_siren);
        grStartFogFade(e->fog_entry);
    }
}

void CityEvent_ForceStart(s32 ev)
{
    EvFuncs* data;
    s32 i;
    s32 n;
    EvState* gep;

    if (stc_eventCheck_gobj == NULL) {
        return;
    }
    gep = stc_eventCheck_gobj->user_data;
    if (gep->state != 0) {
        return;
    }
    data = CityEvent_FuncTable;
    if (data[ev].check != NULL && data[ev].check(gep) == 0) {
        n = gep->reserve_kind_num;
        for (i = 0; i < n; i++) {
            if (gep->reserve_kind[i] == ev) {
                return;
            }
        }
        if (n >= 16) {
            __assert((char*)String__greventgenerator_c, 0x7F, "gep->reserve_kind_num < Gr_EventGene_Reserve_Num");
        }
        gep->reserve_kind[gep->reserve_kind_num++] = ev;
        return;
    }
    startEv(gep, ev, gep->data->param);
}

s32 CityEvent_GetActiveKind(void)
{
    if (stc_eventCheck_gobj != NULL) {
        EvState* p = stc_eventCheck_gobj->user_data;
        if (p->state == 2) {
            return p->idx;
        }
    }
    return -1;
}

s32 CityEvent_GetCurrentKind(void)
{
    if (stc_eventCheck_gobj != NULL) {
        EvState* p = stc_eventCheck_gobj->user_data;
        return p->idx;
    }
    return -1;
}

s32 CityEvent_GetActiveElapsedFrames(void)
{
    if (stc_eventCheck_gobj != NULL) {
        EvState* p = stc_eventCheck_gobj->user_data;
        if (p->state == 2) {
            return p->timer;
        }
    }
    return 0;
}

s32 CityEvent_GetKindUseCount(s32 i)
{
    if (stc_eventCheck_gobj != NULL) {
        EvState* p = stc_eventCheck_gobj->user_data;
        return p->use_count[i];
    }
    return 0;
}
