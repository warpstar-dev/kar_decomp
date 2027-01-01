/*
 * KirbyMgr, the race-state manager: its ctor, the Kirbys it makes, the per-frame update with the ranking, and the template
 * members it instantiates: std::sort of the ranking, the camera targets' vector, the managers' pooled lists.
 */
#include "types.h"
#include "game/a2d_vec3.h"
#include "sysdolphin/baselib/random.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"
#include "msl/tree_t.h"
#include "game/objcollect.h"
#include "game/a2d_objlist.h"
#include "game/colldobjdesc.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/controller.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/displayfunc.h"
#include "sysdolphin/baselib/state.h"
#include "msl/runtime.h"
#include "msl/NMWException.h"
#include "msl/string.h"
#include "msl/math.h"
#include "msl/memory_t.h"
#include "msl/algorithm_t.h"
#include "msl/stdlib.h"
#include "msl/stdio.h"
#include "msl/ansi_files.h"
#include "game/heap.h"
#include "game/kar_cpp.h"
#include "game/a2d_gamelists.h"
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbymgr.h"
#include "game/a2d_routelists.h"
#include "game/a2d_weaponlists.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_route.h"
#include "game/a2d_kirby.h"
#include "game/a2d_kirbyfull.h"
#include "game/a2d_audience.h"
#include "game/a2d_sector.h"
#include "game/a2d_refract.h"
#include "game/a2d_effector.h"
#include "game/a2d_kurakko.h"
#include "game/a2d_rumble.h"
#include "game/a2d_math.h"
#include "game/a2d_unit.h"
#include "game/a2d_sound.h"
#include "game/a2d_gamesession.h"
#include "game/lbaudio.h"
#include "game/a2d_gameobjdtors.h"
#include "game/fl_scene.h"

/* the managers' ctors, inlined into KirbyMgr's */
inline MineMgr::MineMgr(ArcHdr* arc)
{
    data = FL_GetSceneModel(FL_LoadScene(FL_ArchiveFindData(arc, "OB2100.tm")), 0);
}
inline EmberMgr::EmberMgr() : hitMax(0) {}
inline SmokeMgr::SmokeMgr() {}
inline MissileMgr::MissileMgr(ArcHdr* arc)
{
    data = FL_GetSceneModel(FL_LoadScene(FL_ArchiveFindData(arc, "OB0700.tm")), 0);
}
/* KurakkoMgr's: FL_GetSceneModel(h, 0) with the result in a local (KirbyMgr's ctor keeps this / info in r30 / r31 only with it) */
inline DynamicModelDesc* getFirstModel(SceneDesc* h)
{
    DynamicModelDesc* r;
    if (h->models == NULL || (r = h->models[0]) == NULL) r = 0;
    return r;
}
inline KurakkoMgr::KurakkoMgr(ArcHdr* arc, s32 cameraKind)
{
    data = getFirstModel(FL_LoadScene(FL_ArchiveFindData(arc, "OB1200.tm")));
    this->cameraKind = cameraKind;
}
inline KirbyEffector::KirbyEffector() {}

static inline s8 sb(const s8& v) { return (s8)(u8)v; }
inline KirbyMgr* GetKirbyMgr() { return dynamic_cast<KirbyMgr*>(Singleton<KirbyMgr>::instance); }

static inline void collect(u8* p, u32& n, u32& i, const RaceInfo* info)
{
    for (i = 0, n = 0; i < 4; i++) {
        if (info->setting.players[i].kind < 2) {
            *p = i;
            n++;
            p++;
        }
    }
}

KirbyMgr::KirbyMgr(ArcHdr* arc, ArcHdr* a2, ArcHdr* a3, const RaceInfo* info)
    : info((RaceInfo*)info), archive(arc), texture(a2), item_mgr(a3, info), item_ball(arc, info->setting.course, sb(this->info->setting.cameraKind)),
      chick_mgr(archive), grenade_mgr(arc), mine_mgr(arc), missile_mgr(arc), kurakko_mgr(arc, (s8)(u8)this->info->setting.cameraKind), phase(2), frame(1)
{
    u8* q;
    u32 k;
    u8* p;
    u8 buf[4];
    u32 n;
    u32 i;

    s8 m = info->setting.mode;

    updated = 0;
    blast = info->setting.blast != 0;
    var_boost = info->setting.boostMode != 0;
    showArrow = 1;
    forceBoost = 0;
    forceBoostValue = 0.0f;
    forceRank = 0;
    forceRankValue = 0;
    if (info->setting.mode == 0 || info->setting.mode == 4 || info->setting.mode == 3) {
        collect(buf, n, i, info);
        {
            q = buf;
            for (k = 0; k < n; k++) {
                u32 j = (u32)((f32)n * HSD_Randf());
                u8 t = *q;
                *q = buf[j];
                q++;
                buf[j] = t;
            }
        }
        for (i = 0; i < 4; i++) {
            if (info->setting.players[i].kind < 2) {
                u8* f = buf;
                while (f != buf + 3 && *f != i) f++;
                startSlot[i] = f - buf;
            }
        }
    } else {
        startSlot[0] = 0;
        startSlot[1] = 0;
        startSlot[2] = 0;
        startSlot[3] = 0;
    }
}

#define ENT(info, i) (&(info)->setting.players[i])

static inline void setX25(RumbleMgr* m, s32 i, u8 v) { m->padEnabled[i] = v; }

extern "C" void KirbyMgr_CreateKirby(KirbyMgr* self, s32 player)
{
    s32 v;
    Kirby* p;

    RefractDisplay_SetDefaultClass();
    Vec a;
    Vec b;
    Route_GetStartPos(getInstance<Route>(), self->startSlot[player], &a, &b);
    if ((s32)self->info->setting.mode == 3) {
        s32 tbl[4] = { 1, 0, 1, 0 };
        v = tbl[player];
    } else {
        v = ENT(self->info, player)->radioControl;
    }
    p = new Kirby(player, v, self->info->setting.course, ENT(self->info, player)->color, self->archive, self->startSlot[player], &a, &b, (f32)ENT(self->info, player)->handicap / 4.0f);
    self->players[player] = kar::auto_ptr<Kirby>(p);
    setX25(getInstance<RumbleMgr>(), player, 0);
    if (ENT(self->info, player)->kind == 0 && ENT(self->info, player)->rumble != 0) {
        setX25(getInstance<RumbleMgr>(), player, 1);
    }
    RefractDisplay_RestoreDefaultClass();
}

extern "C" {
bool KirbyMgr_ByRaceDist(Kirby*, Kirby*);
}

inline bool playing(s32 h) { bool r = lbaudio_IsTrackHandlePlaying(h); return r; }
inline f32 one() { return 1.0f; }

typedef F32ValueOut Dist;
inline s32 operator<(const Dist& a, Dist o) { return a.v < o.v; }
inline s32 dless(const Dist& a, const Dist& b) { return a < b; }
inline const Dist& dmax(const Dist& a, const Dist& b) { return dless(a, b) ? b : a; }
inline Dist operator-(Dist a, Dist b) { return Dist(a.v - b.v); }

inline const f32& fmin_(const f32& a, const f32& b) { return (b < a) ? b : a; }
inline const s32& imax_(const s32& a, const s32& b) { return (a < b) ? b : a; }
inline const s32& imin_(const s32& a, const s32& b) { return (b < a) ? b : a; }
inline const f32& fmax_(const f32& a, const f32& b) { return (a < b) ? b : a; }

inline s32 crossCount2(const Route* rt, Vec* a, const Vec& b) { f32 dist; return Route_CrossGoalLine(rt, a, b, &dist, &dist); }
inline s32 crossCount(const Route* rt, Vec* a, const Vec& b) { return crossCount2(rt, a, b); }
inline s32 volumeFor(f32 d) { f32 a = unitMPerFrame(); f32 b = unitKmPerHour(); f32 v = KirbySound_GetTuningTable()->kirbyHitVolume; return v * ((d * a) / b); }
static inline f32 __ir1(f32 v) { return v; }
inline Vec operator+(Vec a, const Vec& b) { PSVECAdd(&a, &b, &a); return a; }
extern "C" {
void KirbyMgr_Update(KirbyMgr* self, bool replay)
{
    Vec pos[4];
    u32 i, j;
    u32 rank[4];
    f32 best;
    s32 vol;
    Dist lead;
    f32 d;
    Dist lim;
    Kirby* k;

    for (i = 0; i < 4; i++) {
        if (self->players[i].get()) pos[i] = self->players[i]->work.pos;
    }

    if (self->phase != 0) {
        for (i = 0; i < 4; i++) {
            if (self->players[i].get()) {
                f32 f = self->info->setting.players[i].handicap;
                self->players[i]->handicap = f / 4.0f;
                Kirby_Update(self->players[i].get(), self->phase);
                if (self->phase == 2) {
                    if (self->info->setting.mode != 1) {
                        k = self->players[i].get();
                        TopRideItem_SpawnTimed(getInstance<ItemMgr>(), k->rank, &k->work.pos);
                    } else {
                        k = self->players[i].get();
                        ItemMgr* im = getInstance<ItemMgr>();
                        TopRideItem_SpawnTimed(im, 3, &k->work.pos);
                    }
                }
            }
        }
        {
            best = 0.0f;
            for (i = 0; i < 4; i++) {
                if (self->players[i].get() && self->players[i]->CanCollideKirbys()) {
                    for (j = i + 1; j < 4; j++) {
                        if (self->players[j].get() && self->players[j]->CanCollideKirbys()) {
                            d = KirbyMgr_CollideKirbys(self, self->players[i].get(), self->players[j].get());
                            best = fmax_(d, best);
                        }
                    }
                }
            }
            if (0.0f != best && !playing(self->sound.track)) {
                SoundHandle_Play(&self->sound, SFX_a2d_phit1, 0);
                vol = volumeFor(best);
                vol = imax_(vol, 0);
                vol = imin_(vol, 255);
            }
        }
        if (self->phase == 2) {
            for (i = 0; i < 4; i++) {
                if (self->players[i].get()) {
                    Kirby_CollideGround(self->players[i].get());
                    Kirby_CollideWalls(self->players[i].get(), &pos[i]);
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (self->players[i].get()) {
            Kirby* k = self->players[i].get();
            Vec screen = FL_CObj_ProjectPos(getInstance<GameCamera>()->view(), k->GetPos());
            f32 fx = screen.x;
            f32 fy = screen.y;
            self->players[i]->screenX = fx;
            self->players[i]->screenY = fy;
        }
    }
    (getInstance<GameCamera>())->targets.clear();
    for (i = 0; i < 4; i++) {
        if (self->players[i].get() && self->players[i]->cameraTarget) {
            Kirby* k = self->players[i].get();
            GameCamera* cam;
            u32 hidden = k->IsHumanControlled() ? 0 : 1;
            Vec p = k->work.pos + Vec(0.0f, 1.5f, 0.0f);
            f32 px = p.x, py = p.y, pz = p.z;
            cam = getInstance<GameCamera>();
            cam->targets.push_back(GameCameraTarget(px, py, pz, k->work.dir, k->work.vel, hidden));
        }
    }
    for (i = 0; i < 4; i++) {
        if (self->players[i].get()) {
            Kirby* k = self->players[i].get();
            s32 n = crossCount(getInstance<Route>(), &pos[i], k->work.pos);
            if (n > 0) {
                if (k->crossedBack == 0) {
                    k->lap += n;
                    if (k->lap > 0) {
                        k->lastLapFrames = k->lapFrames;
                        k->lapFrames = 0;
                    }
                    if (k->lap > 0) {
                        getInstance<CheckLine>()->Start();
                    }
                } else {
                    k->crossedBack = 0;
                }
            } else if (n < 0) {
                k->crossedBack = 1;
            }
            if (k->finished == 0 && k->lap >= self->info->setting.lapNum && (self->info->setting.mode == 0 || self->info->setting.mode == 1)) {
                k->finished = 1;
                k->raceFrames = self->frame;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (self->players[i].get()) {
            Kirby* k = self->players[i].get();
            f32 dist;
            f32 t;
            ResultRoute r(k->work.pos);
            dist = r.route_dist;
            k->routeDist.v = dist * unitM();
            {
                Route* rt = getInstance<Route>();
                t = __ir1((f32)(k->lap + (k->crossedBack ? -1 : 0)) * __ir1(rt->length) + dist);
            }
            k->raceDist.v = t * unitM();
            {
                lim.v = one() * unitM();
                k->raceDist = dmax(k->raceDist, lim);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (self->players[i].get() && self->players[i]->finished == 0) {
            Kirby* k = self->players[i].get();
            if (k->raceDist.v / unitM() > 0.0f) {
                f32 t = k->raceDist.v / unitM();
                Route* rt = getInstance<Route>();
                k->raceFrames = __cvt_fp2unsigned(((f32)self->frame * ((f32)self->info->setting.lapNum * rt->length)) / t);
            } else {
                k->raceFrames = 0;
            }
        }
    }
    {
        f32 zero = 0.0f;
        lead.v = zero * unitM();
        if (self->players[0].get() && self->players[0]->rank == 0) lead = self->players[0]->raceDist;
        if (self->players[1].get() && self->players[1]->rank == 0) lead = self->players[1]->raceDist;
        if (self->players[2].get() && self->players[2]->rank == 0) lead = self->players[2]->raceDist;
        if (self->players[3].get() && self->players[3]->rank == 0) lead = self->players[3]->raceDist;
        const Dist& lr = lead;
        for (i = 0; i < 4; i++) {
            if (self->players[i].get()) {
                Kirby* k = self->players[i].get();
                k->boost = 0.0f;
                if (self->forceBoost == 0) {
                    switch (self->info->setting.boostMode) {
                    case 1: {
                        const Dist& d = Dist(lr - k->raceDist);
                        KirbyPerform* p = Kirby_GetParam();
                        k->boost = HermitCurve(p->topLerpNormal.key, 5).Eval(d.v / unitM());
                        break;
                    }
                    case 2: {
                        const Dist& d = Dist(lr - k->raceDist);
                        KirbyPerform* p = Kirby_GetParam();
                        k->boost = HermitCurve(p->topLerpStrong.key, 5).Eval(d.v / unitM());
                        break;
                    }
                    }
                } else {
                    k->boost = self->forceBoostValue;
                }
            }
        }
    }
    for (i = 0; i < 4; i++) {
        if (self->players[i].get()) rank[i] = self->players[i]->rank;
    }
    if (self->forceRank == 0) {
        Vector<Kirby*> ranking;
        ranking.reserve(4);
        for (i = 0; i < 4; i++) {
            if (self->players[i].get()) ranking.push_back(self->players[i].get());
        }
        std::sort(ranking.begin(), ranking.end(), KirbyMgr_ByRaceDist);
        for (i = 0; i < ranking.count(); i++) ranking[i]->rank = i;
        std::sort(ranking.begin(), ranking.end(), KirbyMgr_ByRaceTime);
        for (i = 0; i < ranking.count(); i++) ranking[i]->resultRank = i;
    } else {
        if (self->players[0].get()) self->players[0]->rank = self->forceRankValue;
        if (self->players[1].get()) self->players[1]->rank = self->forceRankValue;
        if (self->players[2].get()) self->players[2]->rank = self->forceRankValue;
        if (self->players[3].get()) self->players[3]->rank = self->forceRankValue;
    }
    for (i = 0; i < 4; i++) {
        if (self->players[i].get()) {
            Kirby* k = self->players[i].get();
            if (k->rank != rank[i]) {
                if (rank[i] == 0 && k->rank != 0) {
                    if (k->rankFrames > 720) AudienceHandle_Play(&k->work.audience, 0, 2);
                    else if (k->rankFrames > 360) AudienceHandle_Play(&k->work.audience, 0, 1);
                } else if (rank[i] == 1 && k->rank != 1) {
                    if (k->rankFrames > 720) AudienceHandle_Play(&k->work.audience, 1, 2);
                    else if (k->rankFrames > 360) AudienceHandle_Play(&k->work.audience, 1, 0);
                }
                k->rankFrames = 0;
            } else {
                k->rankFrames++;
            }
        }
    }
    if (self->phase != 0) {
        EnemyMgr_Update(&self->enemy_mgr);
        self->updated = 1;
    }
    if (self->phase == 2) {
        ItemMgr_Update(&self->item_mgr);
        GrenadeMgr_Update(&self->grenade_mgr);
        MineMgr_Update(&self->mine_mgr);
        EmberMgr_Update(&self->ember_mgr);
        SmokeMgr_Update(&self->smoke_mgr);
        MissileMgr_Update(&self->missile_mgr);
        KurakkoMgr_Update(&self->kurakko_mgr, replay);
        TopRideItem_PartyBallUpdate(&self->item_ball, replay);
        self->chick_mgr.Update();
        KirbyEffector_Update(&self->effector);
        self->frame++;
    }
}
}

extern "C" {
bool KirbyMgr_ByRaceTime(Kirby* a, Kirby* b)
{
    if (a->GetRaceFrames() == b->GetRaceFrames()) {
        return (u32)a->startSlot > (u32)b->startSlot;
    }
    return a->GetRaceFrames() < b->GetRaceFrames();
}
}

static inline bool gt(const KirbyScalar& x, KirbyScalar y)
{
    return x.v > y.v;
}

extern "C" bool KirbyMgr_ByRaceDist(Kirby* a, Kirby* b)
{
    return gt(a->GetRaceDist(), b->GetRaceDist());
}

extern "C" void KirbyMgr_Draw(KirbyMgr* self)
{
    if (self->updated != 0) {
        GrenadeMgr_Draw(&self->grenade_mgr);
        MineMgr_Draw(&self->mine_mgr);
        MissileMgr_Draw(&self->missile_mgr);
        KurakkoMgr_Draw(&self->kurakko_mgr);
        if (self->item_ball.timer != 0) {
            self->item_ball.model->disp();
        }
        self->chick_mgr.Draw();
        GXSetZMode(1, 3, 1);
        ItemMgr_Draw(&self->item_mgr);
        HSD_StateInvalidate(-1);
    }
}

inline Vec operator*(Vec a, const f32& s) { PSVECScale(&a, &a, s); return a; }
inline Vec operator-(Vec a, const Vec3& b) { PSVECSubtract(&a, &b, &a); return a; }

inline f32 Dot(const Vec3& a, const Vec3& b) { return PSVECDotProduct(&a, &b); }

inline f32 rate3() {
    return UnitPow<0>(1.0f) * (UnitPow<0>(1.0f) * UnitPow<0>(1.0f));
}

inline f32 scaledRadius(Kirby* o) {
    const KirbyScalar& r = o->GetCollRadius();
    return r.v / unitM();
}

inline f32 factor() {
    f32 v = Kirby_GetParam()->kirbyBounce;
    v *= 0.01f * rate3();
    f32 one = 1.0f;
    return v / (one * rate3());
}

inline f32 Mag(const Vec& a) { return PSVECMag(&a); }
extern "C" f32 KirbyMgr_CollideKirbys(void* unused, Kirby* a, Kirby* b)
{
    f32 dist = Mag(a->work.pos - b->work.pos);
    if (0.0f == dist) {
        return 0.0f;
    }
    f32 rsum = scaledRadius(a);
    rsum += scaledRadius(b);
    if (dist < rsum) {
        Vec dir = b->work.pos - a->work.pos;
        PSVECNormalize(&dir, &dir);
        f32 over = rsum - (dist);
        f32 half = 0.5f;
        b->work.pos += (dir * over) * half;
        Kirby* aa = a;
        aa->work.pos -= (dir * over) * half;
        f32 dv = Dot(b->work.vel - aa->work.vel, dir);
        if (dv < 0.0f) {
            f32 len = PSVECMag(&dir);
            Vec n = dir * (1.0f / len);
            aa->work.vel += n * factor() * dv;
            b->work.vel -= n * factor() * dv;
            Kirby_OnBump(aa);
            Kirby_OnBump(b);
        }
    }
    return 0.0f;
}

