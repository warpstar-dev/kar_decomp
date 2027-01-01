#include "types.h"
#include "sysdolphin/baselib/debug.h"
#include "msl/string.h"
#include "sysdolphin/baselib/memory.h"
#include "sysdolphin/baselib/psstructs.h"
#include "sysdolphin/baselib/particle.h"
#include "sysdolphin/baselib/pslist.h"

#define PS_NUM_LINK 32

static HSD_Particle* activeParticle[PS_NUM_LINK]; /* named by the "activeParticle[pp->linkNo] == pp" assert */
static HSD_Particle *freeParticle;
static s32 var_psListDirty[PS_NUM_LINK];
static HSD_Particle* var_psNoTexEdgeHead[PS_NUM_LINK];
static void synthBssOrder(void) { activeParticle[0] = 0; var_psListDirty[0] = 0; var_psNoTexEdgeHead[0] = 0; }


static HSD_Particle* activeParticle[PS_NUM_LINK];

s32 psInitParticleList(s32 count)
{
    u32* p0 = (u32*) activeParticle;
    s32* p1 = var_psListDirty;
    u32* p2 = (u32*) var_psNoTexEdgeHead;
    s32 i;
    s32 n;
    for (i = 0; i < 4; i++) {
        p0[0] = 0; p1[0] = 0; p2[0] = 0;
        p0[1] = 0; p1[1] = 0; p2[1] = 0;
        p0[2] = 0; p1[2] = 0; p2[2] = 0;
        p0[3] = 0; p1[3] = 0; p2[3] = 0;
        p0[4] = 0; p1[4] = 0; p2[4] = 0;
        p0[5] = 0; p1[5] = 0; p2[5] = 0;
        p0[6] = 0; p1[6] = 0; p2[6] = 0;
        p0[7] = 0; p1[7] = 0; p2[7] = 0;
        p0 += 8;
        p1 += 8;
        p2 += 8;
    }

    freeParticle = NULL;
    n = count - 1;
    while (n >= 0) {
        void* p = HSD_Alloc(0xB0);

        memset(p, 0, 0xB0);
        if (p == NULL) {
            return -1;
        }
        *(u32*) p = (u32) freeParticle;
        freeParticle = p;
        n--;
    }
    return n;
}

void psFreeParticleList(void)
{
    HSD_Particle* node;
    HSD_Particle* next;
    s32 i;

    for (node = freeParticle; node != NULL; node = next) {
        next = node->next;
        HSD_Free(node);
    }
    freeParticle = NULL;

    for (i = 0; i < PS_NUM_LINK; i++) {
        for (node = activeParticle[i]; node != NULL; node = next) {
            next = node->next;
            HSD_Free(node);
        }
        activeParticle[i] = NULL;
        var_psListDirty[i] = 0;
        var_psNoTexEdgeHead[i] = 0;
    }
}

HSD_Particle *psAllocParticle(HSD_Particle **head, s32 linkNo)
{
    HSD_Particle *p;

    if (freeParticle == NULL) {
        freeParticle = HSD_Alloc(0xB0);
        memset(freeParticle, 0, 0xB0);
    }
    p = freeParticle;
    if (p == NULL) {
        return NULL;
    }
    numParticles++;
    if (numParticles > numPeakParticles) {
        numPeakParticles = numParticles;
    }
    freeParticle = p->next;
    if (head == NULL) {
        p->next = activeParticle[linkNo];
        activeParticle[linkNo] = p;
    } else {
        p->next = *head;
        *head = p;
    }
    var_psListDirty[linkNo] = 1;
    return p;
}

void _psListDelete(HSD_Particle* pp, HSD_Particle* parent)
{
    var_psListDirty[pp->linkNo] = 1;

    if (parent == NULL) {
        HSD_ASSERT(0x88, activeParticle[pp->linkNo] == pp);
        activeParticle[pp->linkNo] = pp->next;
    } else {
        HSD_ASSERT(0x8B, parent->next == pp);
        parent->next = pp->next;
    }

    pp->next = freeParticle;
    freeParticle = pp;
    numParticles--;
}

HSD_Particle* _psListGetFirst(s32 linkNo)
{
    ((linkNo >= 0 && linkNo < PS_NUM_LINK) ? (void) 0
     : __assert("pslist.c", 0x98, "linkNo >= 0 && linkNo < PS_NUM_LINK"));
    return activeParticle[linkNo];
}

typedef struct PSParticleBucket {
    HSD_Particle* head;
    HSD_Particle* tail;
} PSParticleBucket;
HSD_Particle* psSortParticleList(s32 linkNo, HSD_Particle** outHead0, HSD_Particle** outHead1)
{
  HSD_Particle *p;
  HSD_Particle *next;
  HSD_Particle *head0;
  HSD_Particle *head1;
  HSD_Particle *tail0;
  u32 mask;
  HSD_Particle *tail1;
  HSD_Particle *result;
  PSParticleBucket buckets[16];
  unsigned long long bucket;
  s32 i;
  p = activeParticle[linkNo];
  if (!var_psListDirty[linkNo])
  {
    if (p == ((void *) 0))
    {
      *outHead0 = (void *) 0;
      *outHead1 = (void *) 0;
      return (void *) 0;
    }
    if (p->kind & 8)
    {
      *outHead0 = p;
    }
    else
    {
      *outHead0 = (void *) 0;
    }
    *outHead1 = var_psNoTexEdgeHead[linkNo];
    return p;
  }
  var_psListDirty[linkNo] = 0;
  if (p == ((void *) 0))
  {
    var_psNoTexEdgeHead[linkNo] = (void *) 0;
    *outHead0 = (void *) 0;
    *outHead1 = (void *) 0;
    return (void *) 0;
  }
  memset(buckets, 0, sizeof(buckets));
  bucket = ((p->kind >> 0x19) & 7) + ((((p->kind >> 3) & 1) ^ 1) * 8);
  buckets[bucket].head = p;
  next = p->next;
  mask = 0x0E000008;
  while (next != ((void *) 0))
  {
    if ((p->kind ^ next->kind) & mask)
    {
      buckets[bucket].tail = p;
      bucket = ((next->kind >> 0x19) & 7) + ((((next->kind >> 3) & 1) ^ 1) * 8);
      if (buckets[bucket].head == ((void *) 0))
      {
        buckets[bucket].head = next;
      }
      else
      {
        buckets[bucket].tail->next = next;
      }
    }
    p = next;
    next = next->next;
  }

  buckets[bucket].tail = p;
  tail0 = (void *) 0;
  head0 = (void *) 0;
  tail1 = (void *) 0;
  head1 = (void *) 0;
  for (i = 0; i < 8; i++)
  {
    if (buckets[i].head != ((void *) 0))
    {
      if (head0 == ((void *) 0))
      {
        head0 = buckets[i].head;
      }
      else
      {
        tail0->next = buckets[i].head;
      }
      tail0 = buckets[i].tail;
    }
  }

  for (i = 8; i < 16; i++)
  {
    if (buckets[i].head != ((void *) 0))
    {
      if (head1 == ((void *) 0))
      {
        head1 = buckets[i].head;
      }
      else
      {
        tail1->next = buckets[i].head;
      }
      tail1 = buckets[i].tail;
    }
  }

  result = (void *) 0;
  if (tail0 != ((void *) 0))
  {
    result = head0;
    tail0->next = head1;
  }
  if (tail1 != ((void *) 0))
  {
    if (result == ((void *) 0))
    {
      result = head1;
    }
    tail1->next = (void *) 0;
  }
  activeParticle[linkNo] = result;
  var_psNoTexEdgeHead[linkNo] = head1;
  *outHead0 = head0;
  *outHead1 = head1;
  return result;
}
