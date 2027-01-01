/* GameEffect, the game object's effect manager: GameEffect_PtclFollowHandle..GameEffect_Draw. The RTTI records, names and
 * base lists its casts read are written out below. */
#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "dolphin/mtxtypes.h"
#include "dolphin/mtx.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/cobj.h"
#include "sysdolphin/baselib/lobj.h"
#include "dolphin/gx.h"
#include "sysdolphin/baselib/state.h"
#include "game/lbarchive.h"
#include "game/mnglobal.h"   /* SceneDesc: the "_scene_data" sections */
#include "game/lblight.h"    /* LightList: SceneDesc.lights */
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/particle.h"
#include "game/a2d_effect.h"
#include "game/a2d_sound.h"
#include "game/objcollect.h"
#include "game/a2d_commicsign.h"
#include "game/a2d_modeleffect.h"
#include "game/a2d_wipeeffect.h"
#include "game/a2d_postdraw.h"
#include "game/a2d_gameeffect.h"
#include "game/a2d_blur.h"
#include "sysdolphin/baselib/psdisp.h"
#include "sysdolphin/baselib/generator.h"
#include "game/kar_cpp.h"
#include "game/a2d_game_lib.h"
#include "game/a2d_base.h"

/* the lists' first objects; the records of all seven classes stand in this order at the head of .data */
inline ModelEffectRipple* FirstModelEffectRipple() { return dynamic_cast<ModelEffectRipple*>(ObjCollect<ModelEffectRipple>::head); }
#include "game/a2d_effectlists.h"
inline EffectMapFade* FirstEffectMapFade() { return dynamic_cast<EffectMapFade*>(ObjCollect<EffectMapFade>::head); }

/* the live EffectHandle whose generator has the same id as `gen` and that follows a velocity */
static inline EffectHandle* findById(HSD_Generator* gen)
{
    EffectHandle* p;
    for (p = dynamic_cast<EffectHandle*>(ObjCollect<EffectHandle>::head); p != 0; p = p->nextT()) {
        if (p->gen != 0 && p->gen->idnum == gen->idnum && p->velp != 0) {
            return p;
        }
    }
    return 0;
}

/* particle callback (HSD_Particle.callback form) */
s32 GameEffect_PtclFollowHandle(HSD_Particle* pp)
{
    EffectHandle* p = findById(pp->gen);
    if (p != 0 && p->velp != 0) {
        pp->vel_flags |= 2;
        pp->fric2 = 1.0f;
        pp->vel2.x = p->velp->x;
        pp->vel2.y = 0.0f;
        pp->vel2.z = p->velp->z;
    }
    return 0;
}

extern "C" {
/* the user function table GameEffect_OnGenSpawn gives a generator whose parent belongs to a placed EffectHandle */
HSD_PSUserFunc GameEffect_PtclFollowUserFunc = {(int (*)(HSD_Particle*))GameEffect_PtclFollowHandle, 0, 0};
}

extern "C" s32 GameEffect_OnGenKill(void* a)
{
    GameEffect_ReleaseGenerator(dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance), a);
    return 0;
}

/* GameEffect_OnGenSpawn: the particle-generator hook GameEffect::Memento's ctor (GameEffect_Memento_Init) installs: when the parent
 * generator belongs to an EffectHandle with a followed velocity, the new generator gets the user function GameEffect_PtclFollowUserFunc; every generator
 * gets the kill callback GameEffect_OnGenKill. */

static inline EffectHandle* findByGen(HSD_Generator* gen)
{
    EffectHandle* p;
    for (p = dynamic_cast<EffectHandle*>(ObjCollect<EffectHandle>::head); p != NULL;
         p = p->nextT()) {
        if (p->gen == gen && p->velp != NULL) {
            return p;
        }
    }
    return 0;
}

extern "C" void GameEffect_OnGenSpawn(HSD_Generator* parent, HSD_Generator* gen)
{
    if (parent != NULL) {
        EffectHandle* p = findByGen(parent);
        if (p != NULL && p->velp != NULL) {
            psSetUserFunc(gen, &GameEffect_PtclFollowUserFunc);
        }
    }
    gen->callback = (void (*)(HSD_Generator*))GameEffect_OnGenKill;
}

/* the work of the generators' kill callback (GameEffect_OnGenKill calls it): the EffectHandle still holding the dying generator lets go of it */
extern "C" void GameEffect_ReleaseGenerator(void* self, void* key)
{
    EffectHandle* o;
    for (o = dynamic_cast<EffectHandle*>(ObjCollect<EffectHandle>::head); o != NULL; o = o->nextT()) {
        if (o->gen == (HSD_Generator*)key) {
            o->gen = 0;
            return;
        }
    }
}

extern "C" void GameEffect_Memento_Init(GameEffect_Memento* self) {
    void* c;
    s32* b;
    s32* d;
    s32* a;

    psInitParticle(0);
    psInitGenerator(0);
    psInitAppSRT(0x40, 0x80);
    HSD_JObjSetJSoundCallback(psCreateGeneratorAtJObj);
    HSD_JObjSetDPtclCallback(psCreateGeneratorOnJObj);
    HSD_JObjSetPtclTargetCallback(psSetPointJObjNodup);
    var_psChildGeneratorCallback = (void (*)(HSD_Generator*, HSD_Generator*, s32, s32)) GameEffect_OnGenSpawn; /* the hook ignores bank / idx */
    lbArchive_LoadSections(self->common, &a, "a2dcommon_form", &b, "a2dcommon_ptcl", &c, "a2dcommon_ref", &d, "a2dcommon_texg", 0);
    self->common_bank = ((u16*)b)[1];
    psInitDataBank(self->common_bank, b, d, c, a);
    lbArchive_LoadSections(self->course, &a, "course_form", &b, "course_ptcl", &c, "course_ref", &d, "course_texg", 0);
    self->course_bank = ((u16*)b)[1];
    psInitDataBank(self->course_bank, b, d, c, a);
}

static inline void aud(DynamicModelDesc* a) {
    ModelEffectRipple* n;
    for (n = dynamic_cast<ModelEffectRipple*>(ObjCollect<ModelEffectRipple>::head); n; n = n->nextT()) {
        n->SetModel(a);
    }
}
#define ASSERT(cond, line, file, msg) if (!(cond)) __assert(file, line, msg)

inline void EffectLanternContainer::setModel(DynamicModelDesc* model)
{
    anim = model;
    if (anim) {
        EffectLantern* n;
        for (n = dynamic_cast<EffectLantern*>(ObjCollect<EffectLantern>::head); n; n = n->nextT()) {
            EffectLantern_SetModel(n, model);
        }
    }
}

inline void EffectLanternContainer::update()
{
    EffectLantern* n;
    for (n = dynamic_cast<EffectLantern*>(ObjCollect<EffectLantern>::head); n != NULL; n = n->nextT()) {
        EffectLantern_Update(n, cobj);
    }
}

inline void ModelEffectContainer::updateRipples()
{
    ModelEffectRipple* ripple;
    for (ripple = dynamic_cast<ModelEffectRipple*>(ObjCollect<ModelEffectRipple>::head); ripple != NULL; ripple = ripple->nextT()) {
        ripple->Update();
    }
}

inline void EffectMapFadeContainer::update()
{
    EffectMapFade* fade;
    for (fade = dynamic_cast<EffectMapFade*>(ObjCollect<EffectMapFade>::head); fade != NULL; fade = fade->nextT()) {
        EffectMapFade_Update(fade);
    }
}

inline void CommicSignContainer::update()
{
    CommicSign* sign;
    for (sign = dynamic_cast<CommicSign*>(ObjCollect<CommicSign>::head); sign != NULL; sign = sign->nextT()) {
        CommicSign_Update(sign);
    }
}

inline void PostDrawEffectContainer::update()
{
    PostDrawEffect* n;
    for (n = dynamic_cast<PostDrawEffect*>(ObjCollect<PostDrawEffect>::head); n != NULL; n = n->nextT()) {
        n->Update();
    }
}

inline void WipeEffectContainer::setScene(SceneDesc* desc)
{
    scene = desc;
    if (scene) {
        DynamicModelDesc* model = scene->models[0];
        ASSERT(model, 0x7D, "a2d_wipeeffect.h", "model");
        WipeEffectContainer_LoadModel(this, model->joint);
        WipeEffectContainer_SetAnim(this, model, kind);
        cobj = HSD_CObjLoadDesc(scene->cameras->desc);
        lobj = HSD_LObjLoadDesc(scene->lights[0]->desc);
    }
}

inline void CommicSignContainer::setScene(SceneDesc* desc)
{
    CommicSign* n;
    DynamicModelDesc* m = desc->models[0];
    ASSERT(m, 0xBE, "a2d_commicsign.h", "model");
    model = m;
    for (n = dynamic_cast<CommicSign*>(ObjCollect<CommicSign>::head); n; n = n->nextT()) {
        DynamicModelDesc* mm = model;
        if (mm) {
            HSD_Joint* d;
            n->anim = mm;
            d = mm->joint;
            if (!n->jobj_) {
                n->jobj_ = HSD_JObjLoadJoint(d);
                ASSERT(n->jobj_, 0x48, "a2d_commicsign.h", "jobj_");
                HSD_JObjSetFlagsAll(n->jobj_, 0x10);
            }
        }
    }
    cobj = HSD_CObjLoadDesc(desc->cameras->desc);
}

extern "C" void GameEffect_LoadAssets(GameEffect* self, char* courseFile) {
    DynamicModelDesc* modelset;
    SceneDesc* scenedesc;
    HSD_ImageDesc* image_desc;
    DynamicModelDesc* desc;

    modelset = 0;
    lbArchive_LoadSections(self->memento->common, &modelset, "a2dEF_CM00_TopN_model_set", 0);
    ASSERT(modelset, 0xAB, "a2d_game_effect.cpp", "modelset");
    self->lantern->setModel(modelset);

    scenedesc = 0;
    lbArchive_LoadSections(self->memento->common, &scenedesc, "a2dEF_CM01_scene_data", 0);
    ASSERT(scenedesc, 0xB1, "a2d_game_effect.cpp", "scenedesc");
    self->wipe->setScene(scenedesc);

    scenedesc = 0;
    lbArchive_LoadSections(self->memento->common, &scenedesc, "a2dEF_CM03_scene_data", 0);
    ASSERT(scenedesc, 0xB7, "a2d_game_effect.cpp", "scenedesc");
    self->commicSign->setScene(scenedesc);

    scenedesc = 0;
    lbArchive_LoadSections(self->memento->common, &scenedesc, "a2dEF_CM04_scene_data", 0);
    if (modelset) {
        self->modelEffects->models[3] = scenedesc->models[0];
    }

    {
        u32 i;
        for (i = 0; i < 7; i++) {
            image_desc = 0;
            lbArchive_LoadSections(self->memento->common, &image_desc, GameEffect_GetImageName(i), 0);
            ASSERT(image_desc, 0xC3, "a2d_game_effect.cpp", "image_desc");
            self->images[i] = image_desc;
        }
    }

    if (courseFile) {
        desc = 0;
        lbArchive_LoadSections(self->memento->course, &desc, "a2dEF_B500_TopN_model_set", 0);
        {
            DynamicModelDesc* const a = desc;
            if (a) {
                self->modelEffects->models[1] = a;
                aud(a);
            }
        }
        desc = 0;
        lbArchive_LoadSections(self->memento->course, &desc, "a2dEF_B501_TopN_model_set", 0);
        if (desc) {
            self->modelEffects->models[2] = desc;
        }
    }
}

/* The containers come from the global operator new. A class-level `operator new` compiles to other registers. */
inline ModelEffectContainer::ModelEffectContainer()
{
    models[0] = 0;
    models[1] = 0;
    models[2] = 0;
    models[3] = 0;
}

inline PostDrawEffectContainer::PostDrawEffectContainer(GameEffect* effect, HSD_CObj* cobj)
{
    efbImage = &effect->efbImage;
    orthoCObj = FL_CObjCreateOrtho(0x280, 0x1E0);
    this->cobj = cobj;
    maxWidth = efbImage->width;
    maxHeight = efbImage->height;
}

inline WipeEffectContainer::WipeEffectContainer()
{
    scene = 0;
    jobj_ = 0;
    cobj = 0;
    lobj = 0;
    orthoCObj = FL_CObjCreateOrtho(0x280, 0x1E0);
    playing = 0;
    kind = 0;
}

inline EffectLanternContainer::EffectLanternContainer(HSD_CObj* cobj)
{
    FL_ImageAlloc(&image, 0x294, 0x1E0, GX_TF_RGB565);
    orthoCObj = FL_CObjCreateOrtho(0x280, 0x1E0);
    this->cobj = cobj;
}

inline EffectSlideBlurMgr::EffectSlideBlurMgr() { }

inline EffectMapFadeContainer::EffectMapFadeContainer()
{
    orthoCObj = FL_CObjCreateOrtho(0x280, 0x1E0);
}

inline CommicSignContainer::CommicSignContainer() { model = 0; }

/* the dtors: out of line in the game-mode file; here each brings its class's tables, which the linker drops as duplicates */
inline ModelEffectContainer::~ModelEffectContainer() {}
inline PostDrawEffectContainer::~PostDrawEffectContainer() {}
inline WipeEffectContainer::~WipeEffectContainer() {}
inline EffectLanternContainer::~EffectLanternContainer() {}
inline EffectSlideBlurMgr::~EffectSlideBlurMgr() {}
inline EffectMapFadeContainer::~EffectMapFadeContainer() {}
inline CommicSignContainer::~CommicSignContainer() {}
inline GameEffect::~GameEffect() {}

GameEffect::GameEffect(HSD_CObj* cobj, GameEffect_Memento* memento) : modelEffects(0), memento(memento)
{
    Singleton<GameEffect>::instance = this;
    FL_ImageAlloc(&var_image, 0x294, 0x1E0, GX_TF_RGB565);
    FL_ImageAlloc(&efbImage, 0x294, 0x1E0, GX_TF_RGB565);
    orthoCObj = FL_CObjCreateOrtho(0x280, 0x1E0);
    modelEffects = kar::auto_ptr<ModelEffectContainer>(new ModelEffectContainer);
    postDraw = kar::auto_ptr<PostDrawEffectContainer>(new PostDrawEffectContainer(this, cobj));
    wipe = kar::auto_ptr<WipeEffectContainer>(new WipeEffectContainer);
    lantern = kar::auto_ptr<EffectLanternContainer>(new EffectLanternContainer(cobj));
    slideBlur = kar::auto_ptr<EffectSlideBlurMgr>(new EffectSlideBlurMgr);
    mapFade = kar::auto_ptr<EffectMapFadeContainer>(new EffectMapFadeContainer);
    commicSign = kar::auto_ptr<CommicSignContainer>(new CommicSignContainer);
    this->cobj = cobj;
    psSetBillboardCamera(cobj);
    GameEffect_LoadAssets(this, memento->courseFileName);
}

/* the per-frame update of every effect list */
void GameEffect::UpdateAllEffects()
{
    EffectHandle* h2;
    EffectHandle* h;
    ModelEffect* o;

    lantern->update();
    modelEffects->updateRipples();
    for (o = dynamic_cast<ModelEffect*>(ObjCollect<ModelEffect>::head); o != NULL; o = o->nextT()) {
        o->Update();
    }
    mapFade->update();
    commicSign->update();
    for (h = dynamic_cast<EffectHandle*>(ObjCollect<EffectHandle>::head); h != NULL; h = h->nextT()) {
        if (h->id != 0x7531) {
            h->frame++;
            if (h->hook != NULL) {
                ((void (*)(EffectHandle*))h->hook)(h);
            }
        }
    }
    for (h2 = dynamic_cast<EffectHandle*>(ObjCollect<EffectHandle>::head); h2 != NULL; h2 = h2->nextT()) {
        if (h2->id == 0x7531) {
            continue;
        }
        if (h2->var_stopDelay != 0) {
            h2->var_stopDelay--;
        } else if (h2->var_autoStop != 0) {
            EffectHandle_Stop(h2, 0);
            continue;
        }
        if (h2->mode == 2) {
            Vec3* p = h2->posp;
            Quaternion* q = h2->rotp;
            if (p != NULL || q != NULL) {
                HSD_Generator* g = h2->gen;
                if (g != NULL && g->appsrt != NULL) {
                    if (p != NULL) {
                        HSD_psAppSRT* x = g->appsrt;
                        x->translate.x = p->x;
                        x->translate.y = p->y;
                        x->translate.z = p->z;
                    }
                    if (q != NULL) {
                        HSD_psAppSRT* x = g->appsrt;
                        x->rot.x = q->x;
                        x->rot.y = q->y;
                        x->rot.z = q->z;
                        x->rot.w = q->w;
                    }
                    if (h2->var_posSet != 0) {
                        PSVECAdd(&g->appsrt->translate, &h2->pos, &g->appsrt->translate);
                    }
                }
            }
        }
    }
    psInterpretParticles(0);
    psUpdateGenerators(0);
    postDraw->update();
    WipeEffectContainer_Update(wipe.ptr);
    EffectSlideBlurMgr_UpdateAllObjects(slideBlur.ptr);
}

/* GameEffect_Draw: GameEffect's display (Draw__12GameModeDemoFv passes the game object's GameEffect): every ModelEffect, then the
 * particles of the three link passes, all through the GameEffect's camera; then the post-draw pass 0. */

extern "C" void GameEffect_Draw(GameEffect* self)
{
    ModelEffect* p;
    GXInvalidateVtxCache();
    GXInvalidateTexAll();
    if ((s32)HSD_CObjSetCurrent(self->cobj)) {
        for (p = dynamic_cast<ModelEffect*>(ObjCollect<ModelEffect>::head); p != 0;
             p = p->nextT()) {
            p->Draw();
        }
        psDispParticles(0xffff, 0);
        HSD_StateSetColorUpdate(1);
        psDispParticles(0xffff, 1);
        HSD_StateSetColorUpdate(1);
        psDispParticles(0xffff, 2);
        HSD_CObjEndCurrent();
    }
    PostDrawEffectContainer_Draw(self->postDraw.ptr, 0);
}
