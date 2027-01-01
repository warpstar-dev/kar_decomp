/* particle data banks (psInitDataBank*), particle creation and the point-jobj / kill API */
#include "types.h"
#include "dolphin/os/OSError.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/particle.h"
#include "sysdolphin/baselib/generator.h"
#include "sysdolphin/baselib/pslist.h"
#include "sysdolphin/baselib/jobj.h"
#include "sysdolphin/baselib/object.h"
#include "sysdolphin/baselib/debug.h"

u32* var_psRefArray[64];
int psNumTexGroup[64];
HSD_PSTexGroup** psTexGroupArray[64];
HSD_PSFormGroup** psFormGroupArray[64];
int psNumCmdList[64];
HSD_PSCmdList** psCmdListArray[64];
u16 numParticles;
u16 numGenerators;
u16 numAppSRT;
u16 numPeakParticles;
u16 numPeakGenerators;
u16 numPeakAppSRT;
int (**psCallback)(HSD_Particle* pp);

void psInitDataBankLoad(s32 bank, s32* cmdBank, s32* texBank, void* ref, s32* formBank)
{
    u16 version;

    if (formBank != NULL && *formBank != *texBank) {
        OSPanic("particle.c", 93, "illigal form data (strange number of group)\n");
    }

    var_psRefArray[bank] = (u32*) ref;
    psNumTexGroup[bank] = *texBank;
    psTexGroupArray[bank] = (HSD_PSTexGroup**) (texBank + 1);
    if (formBank != NULL) {
        psFormGroupArray[bank] = (HSD_PSFormGroup**) (formBank + 1);
    } else {
        psFormGroupArray[bank] = NULL;
    }

    version = *(u16*)cmdBank;
    switch (version) {
    case 0:
        psNumCmdList[bank] = cmdBank[1];
        psCmdListArray[bank] = (HSD_PSCmdList**) (cmdBank + 2);
        break;
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43: {
        s32 count = cmdBank[1];
        psNumCmdList[bank] = cmdBank[2] + count;
        psCmdListArray[bank] = (HSD_PSCmdList**) (cmdBank + 3 - count);
        break;
    }
    default:
        OSPanic("particle.c", 123, "psInitDataBanks: unknown version\n");
    }
}

void psInitDataBankLocate(s32* cmdBank, s32* texBank, s32* formBank)
{
    HSD_PSTexGroup* tg;
    s32 i;
    s32 start;
    s32 j;
    s32* forms;
    HSD_PSFormGroup* fg;
    s32 end;
    s32** cmds;
    HSD_PSTexGroup** groups;
    s32 n;

    switch (*(u16*) cmdBank) {
    case 0:
        end = cmdBank[1];
        cmds = (s32**) (cmdBank + 2);
        start = 0;
        for (i = 0; i < end; i++) {
            cmdBank[i + 2] += (s32) cmdBank;
        }
        break;
    case 0x40:
    case 0x41:
    case 0x42:
    case 0x43:
        start = cmdBank[1];
        end = cmdBank[2] + start;
        cmds = (s32**) (cmdBank + 3) - start;
        for (i = 0; i < cmdBank[2]; i++) {
            if (cmdBank[i + 3] != 0) {
                cmdBank[i + 3] += (s32) cmdBank;
            }
        }
        break;
    }

    for (i = start; i < end; i++) {
        if (cmds[i] != NULL) {
            cmds[i][2] &= 0xF1FFFFFF;
            cmds[i][2] |= 0x08000000;
        }
    }

    n = texBank[0];
    groups = (HSD_PSTexGroup**) (texBank + 1);
    forms = (s32*) groups;
    for (i = 1; i <= n; i++) {
        if (*forms != 0) {
            *forms += (s32) texBank;
        }
        forms++;
    }

    for (i = 0; i < n; i++) {
        if (groups[i] != NULL) {
            for (j = 0; j < groups[i]->num; j++) {
                if (groups[i]->texTable[j] != 0) {
                    groups[i]->texTable[j] += (u32) texBank;
                }
            }
            tg = groups[i];
            if (tg->fmt == 8 || tg->fmt == 9 || tg->fmt == 10) {
                if (tg->palflag & 1) {
                    if (tg->texTable[tg->num] != 0) {
                        tg->texTable[tg->num] += (u32) texBank;
                    }
                } else if (tg->palnum != 0) {
                    for (j = tg->num; j < groups[i]->num + groups[i]->palnum; j++) {
                        if (groups[i]->texTable[j] != 0) {
                            groups[i]->texTable[j] += (u32) texBank;
                        }
                    }
                } else {
                    for (j = tg->num; j < groups[i]->num * 2; j++) {
                        if (groups[i]->texTable[j] != 0) {
                            groups[i]->texTable[j] += (u32) texBank;
                        }
                    }
                }
            }
        }
    }

    if (formBank == NULL) {
        return;
    }
    for (i = 1; i <= n; i++) {
        if (formBank[i] != 0) {
            formBank[i] += (s32) formBank;
            fg = (HSD_PSFormGroup*) formBank[i];
            for (j = 0; j < fg->num; j++) {
                if (fg->formTable[j] != NULL) {
                    fg->formTable[j] += (u32) formBank;
                }
            }
        }
    }
}

void psInitDataBank(s32 bank, s32* cmdBank, s32* texBank, void* ref, s32* formBank)
{
    if (bank < 0x40) {
        psInitDataBankLocate(cmdBank, texBank, formBank);
        psInitDataBankLoad(bank, cmdBank, texBank, ref, formBank);
    }
}

HSD_JObj* psPointJObj[256];

void psInitParticle(int arg)
{
    int i;
    psInitParticleList(arg);
    numParticles = 0;
    numPeakParticles = 0;
    for (i = 0; i < 64; i++) {
        psNumCmdList[i] = 0;
        psNumTexGroup[i] = 0;
        psCmdListArray[i] = NULL;
        psTexGroupArray[i] = NULL;
        psFormGroupArray[i] = NULL;
        var_psRefArray[i] = NULL;
    }
    psCallback = NULL;
    for (i = 0; i < 256; i++) {
        psPointJObj[i] = NULL;
    }
}

void psRemoveParticle(void) {
    int i;
    psKillAllParticle();
    psKillAllGenerator();
    psFreeParticleList();
    for (i = 0; i < 64; i++) {
        psNumCmdList[i] = 0;
        psNumTexGroup[i] = 0;
        psCmdListArray[i] = NULL;
        psTexGroupArray[i] = NULL;
        psFormGroupArray[i] = NULL;
        var_psRefArray[i] = NULL;
    }
    psClearPointJObj();
}

HSD_Particle* psGenerateParticle0(HSD_Particle** head, s32 linkNo, s32 bank, s32 unused6, s32 unused7, u32 kind, s32 texGroup,
                          u8* list, s32 life, f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz, f32 size, f32 grav,
                          f32 fric, s32 palflag, HSD_Generator* gp, s32 flgInterpret)
{
    HSD_Particle* pp;
    s16 cmd_wait;

    pp = psAllocParticle(head, linkNo);
    if (pp == NULL) {
        return NULL;
    }

    if (gp != NULL) {
        pp->idnum = gp->idnum;
    } else {
        pp->idnum = psGetNewIDNum();
    }

    pp->appsrt = NULL;
    if (gp != NULL && gp->appsrt != NULL) {
        psAttachParticleAppSRT(pp, gp->appsrt);
    }

    pp->bank = bank;
    pp->linkNo = linkNo;
    pp->kind = kind;
    pp->texGroup = texGroup;
    pp->pos.x = x;
    pp->pos.y = y;
    pp->pos.z = z;
    pp->vel.x = vx;
    pp->vel.y = vy;
    pp->vel.z = vz;
    pp->size = size;
    pp->grav = grav;
    pp->fric = fric;
    pp->life = (u16) (life + 1);
    pp->cmdList = list;
    pp->cmdMarkPtr = 0;
    pp->cmdPtr = 0;

    if (palflag != 0) {
        pp->kind = pp->kind | 0x10;
    }

    if (list != NULL) {
        cmd_wait = 1;
    } else {
        cmd_wait = 0;
    }
    pp->cmdWait = cmd_wait;
    pp->poseNum = 0;
    pp->palNum = 0xFF;
    pp->primCol.a = 0xFF;
    pp->primCol.b = 0xFF;
    pp->primCol.g = 0xFF;
    pp->primCol.r = 0xFF;
    pp->envCol.a = 0;
    pp->envCol.b = 0;
    pp->envCol.g = 0;
    pp->envCol.r = 0;
    pp->envColCount = 0;
    pp->primColCount = 0;
    pp->sizeCount = 0;
    pp->envColRemain = 0;
    pp->primColRemain = 0;
    pp->aCmpMode = 0x33;
    if (((pp->kind >> 22) & 3) >= 2) {
        pp->aCmpParam1 = 0;
    } else {
        pp->aCmpParam1 = 1;
    }
    pp->aCmpParam2 = 0xFF;
    pp->aCmpRemain = 0;
    pp->aCmpCount = 0;
    pp->rotateCount = 0;
    pp->rotateAccel = 0.0F;
    pp->rotateTarget = 0.0F;
    pp->rotate = 0.0F;
    pp->gen = gp;
    if (gp != NULL) {
        gp->numChild = gp->numChild + 1;
    }

    pp->pJObjOfs = 0;
    pp->matColRemain = 0;
    pp->matColCount = 0;
    pp->matRGB = 0xFF;
    pp->matA = 0xFF;
    pp->ambColRemain = 0;
    pp->ambColCount = 0;
    pp->ambRGB = 0xFF;
    pp->ambA = 0xFF;
    pp->trail = 1.0F;
    pp->vel_flags = 0;
    pp->userdata = NULL;

    if (gp != NULL) {
        if (gp->userfunc != NULL) {
            if (gp->userfunc->hookCreate != NULL) {
                gp->userfunc->hookCreate(pp);
            }
        }
    }

    pp->callback = NULL;
    if (flgInterpret != 0) {
        psInterpretParticle(pp, 0);
    }
    return pp;
}

HSD_Particle* psGenerateParticleID0(HSD_Particle** head, s32 linkNo, s32 bank, s32 id, s32 flgInterpret)
{
    HSD_PSCmdList* cl;
    HSD_PSTexGroup* tg;

    if (linkNo >= 0x20) {
        return NULL;
    }
    if (bank >= 0x40) {
        return NULL;
    }
    if (id >= psNumCmdList[bank]) {
        return NULL;
    }
    cl = psCmdListArray[bank][id];
    if (cl == NULL) {
        return NULL;
    }
    tg = psTexGroupArray[bank][cl->texGroup];
    return psGenerateParticle0(head, linkNo, bank, (s32) tg, 0, cl->kind, cl->texGroup, cl->cmdList, cl->life,
                       0.0F, 0.0F, 0.0F, cl->vx, cl->vy, cl->vz, cl->size, cl->grav, cl->fric, tg != NULL ? tg->palflag : 0, NULL, flgInterpret);
}

void psGenerateParticle(s32 linkNo, s32 bank, s32 unused7, u32 kind, s32 texGroup, u8* list, s32 life, s32 palflag, f32 x, f32 y, f32 z, f32 vx, f32 vy, f32 vz, f32 size, f32 grav, f32 fric, HSD_Generator* gp)
{
    psGenerateParticle0(NULL, linkNo, bank, kind, unused7, kind, texGroup, list, life, x, y, z, vx, vy, vz, size, grav, fric, palflag, gp, 1);
}

void psKillAllParticle(void)
{
    HSD_Particle* q;
    HSD_Particle* prev;
    HSD_Particle* next;
    HSD_Particle* pp;
    s32 i;

    for (i = 0; i < 32; i++) {
        for (pp = _psListGetFirst(i); pp != NULL; pp = next) {
            next = pp->next;
            prev = NULL;
            for (q = _psListGetFirst(pp->linkNo); q != NULL; q = q->next) {
                if (q == pp) {
                    if (pp->gen != NULL) {
                        pp->gen->numChild--;
                    }
                    if (pp->appsrt != NULL) {
                        psRemoveParticleAppSRT(pp);
                    }
                    psDeletePntJObjwithParticle(q);
                    _psListDelete(q, prev);
                    if (pp->gen != NULL && pp->gen->userfunc != NULL && pp->gen->userfunc->hookDelete != NULL) {
                        pp->gen->userfunc->hookDelete(pp);
                    }
                    break;
                }
                prev = q;
            }
        }
    }
}

void psSetPointJObj(s32 index, HSD_JObj* jobj)
{
    if (index < 0 || index > 256) {
        return;
    }

    if (index != 0) {
        HSD_JObj** p = psPointJObj;
        HSD_JObj* old;
        p += index;
        old = *--p;
        if (old != jobj) {
            if (old != NULL) {
                HSD_JObjUnref(old);
            }
            *p = jobj;
            HSD_JObjRef(jobj);
        }
    } else {
        s32 i;
        for (i = 0; i < 256; i++) {
            if (psPointJObj[i] == jobj) {
                HSD_JObjUnref(psPointJObj[i]);
                psPointJObj[i] = NULL;
            }
        }
    }
}

void psSetPointJObjNodup(HSD_JObj* jobj, s32 index)
{
    HSD_JObj** p;
    s32 i;
    HSD_JObj* old;

    if (index < 0 || index > 256) {
        return;
    }

    for (i = 0; i < 256; i++) {
        if (psPointJObj[i] == jobj) {
            HSD_JObjUnref(psPointJObj[i]);
            psPointJObj[i] = NULL;
        }
    }

    if (index != 0) {
        p = psPointJObj;
        p += index;
        old = *--p;
        if (old != NULL) {
            HSD_JObjUnref(old);
        }
        *p = jobj;
        HSD_JObjRef(jobj);
    }
}

void psClearPointJObj(void)
{
    s32 i;

    for (i = 0; i < 256; i++) {
        if (psPointJObj[i] != NULL) {
            HSD_JObjUnref(psPointJObj[i]);
            psPointJObj[i] = NULL;
        }
    }
}

void psDeletePntJObjwithParticle(HSD_Particle* particle)
{
    u32 flags = (particle)->kind;
    if (flags & 0x8000) {
        HSD_JObj** p = &psPointJObj[(flags >> 12) & 7];
        if (*p != NULL) {
            HSD_JObjUnref(*p);
            *p = NULL;
        }
    }
}

static inline struct HSD_Particle *inline_fn(HSD_Particle *arg0)
{
  return arg0->next;
}
void psKillFamily(u16 idnum, s32 linkNo)
{
  HSD_Particle *prev = (void *) 0;
  HSD_Particle *pp;
  HSD_Particle *next;
  pp = _psListGetFirst(linkNo);
  while (pp != ((void *) 0))
  {
    next = inline_fn(pp);
    if (pp->idnum == idnum)
    {
      if (((void *) 0) != pp->gen)
      {
        pp->gen->numChild--;
      }
      if (pp->appsrt != ((void *) 0))
      {
        psRemoveParticleAppSRT(pp);
      }
      psDeletePntJObjwithParticle(pp);
      _psListDelete(pp, prev);
      if (((pp->gen != ((void *) 0)) && (pp->gen->userfunc != ((void *) 0))) && (pp->gen->userfunc->hookDelete != ((void *) 0)))
      {
        pp->gen->userfunc->hookDelete(pp);
      }
    }
    else
    {
      prev = pp;
    }
    pp = next;
  }

  psKillGeneratorByID(idnum);
}

void psKillGeneratorChild(HSD_Generator *gp)
{
  HSD_Particle *prev;
  HSD_Particle *pp;
  u16 idnum;
  HSD_Particle *next;
  prev = (void *) 0;
  idnum = gp->idnum;
  pp = _psListGetFirst(gp->linkNo);
  while (pp != ((void *) 0))
  {
    next = inline_fn(pp);
    if (((pp->idnum == idnum) && (pp->gen != ((void *) 0))) && (pp->gen == gp))
    {
      if (pp->gen != ((void *) 0))
      {
        pp->gen->numChild--;
      }
      if (pp->appsrt != ((void *) 0))
      {
        psRemoveParticleAppSRT(pp);
      }
      psDeletePntJObjwithParticle(pp);
      _psListDelete(pp, prev);
      if (((pp->gen != ((void *) 0)) && (pp->gen->userfunc != ((void *) 0))) && (pp->gen->userfunc->hookDelete != ((void *) 0)))
      {
        pp->gen->userfunc->hookDelete(pp);
      }
    }
    else
    {
      prev = pp;
    }
    pp = next;
  }

}

void psSetUserFunc(HSD_Generator* gp, HSD_PSUserFunc* userfunc)
{
    gp->userfunc = userfunc;
}
