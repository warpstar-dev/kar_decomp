/* HSD TEV expression DAG (sysdolphin baselib texpdag.c) - the stage scheduler
 * and simplifier behind HSD_TExpCompile (lib/texp.c).  SimplifyByMerge is KAR's
 * SimplifyByMerge revision, unlike the Melee text: konst-aware merges of a
 * TEV child at c_in[0]/c_in[3] (and a_in), with clamp/scale folding.
 */
#include <sysdolphin/baselib/texp.h>

#include <sysdolphin/baselib/debug.h>

#include "msl/string.h"

#include "msl/runtime.h"

/* ---- .data/.sdata layout -------------------------------------------------
 * The .data holds the three pooled
 * assertion strings followed by HSD_TExpSchedule's three static int tables
 * (+0x44 c_in, +0x54 a_in, +0x64 args), then jumptable_80504D30 (+0x78, the
 * 16-entry c_op table of SimplifyThis, 8-byte aligned).
 *
 * The strings are HSD_TExpMakeDag's assert literals, the tables are emitted by
 * HSD_TExpSchedule and the jump table by SimplifyThis.
 */

int assign_reg(int num, u32* arg1, HSD_TExpDag* list, const int* order)
{
    u8 color_refs[4] = { 0 };
    u8 alpha_refs[4] = { 0 };
    HSD_TETev* tev;
    HSD_TExpDag* dag_entry;
    int idx;
    int i;
    int alpha_ref_count;
    int j;
    int min_color_reg = 4;
    int min_alpha_reg = 4;

    for (idx = num - 1; idx >= 0; idx--) {
        dag_entry = &list[order[idx]];
        tev = dag_entry->tev;

        for (i = 0; i < 4; i++) {
            if (HSD_TExpGetType(tev->c_in[i].exp) == HSD_TE_TEV) {
                if (tev->c_in[i].sel == 1) {
                    color_refs[tev->c_in[i].exp->tev.c_dst] -= 1;
                } else {
                    alpha_refs[tev->c_in[i].exp->tev.a_dst] -= 1;
                }
            }
            if (HSD_TExpGetType(tev->a_in[i].exp) == HSD_TE_TEV) {
                alpha_refs[tev->a_in[i].exp->tev.a_dst] -= 1;
            }
        }

        tev = dag_entry->tev;
        alpha_ref_count = tev->c_ref;
        if (alpha_ref_count > 0) {
            for (j = 3; j >= 0; j--) {
                if (color_refs[j] == 0) {
                    color_refs[j] = alpha_ref_count;
                    tev->c_dst = j;
                    if (min_color_reg > j) {
                        min_color_reg = j;
                    }
                    break;
                }
            }
        }
        alpha_ref_count = tev->a_ref;
        if (alpha_ref_count > 0) {
            for (j = 3; j >= 0; j--) {
                if (alpha_refs[j] == 0) {
                    alpha_refs[j] = alpha_ref_count;
                    tev->a_dst = j;
                    if (min_alpha_reg > j) {
                        min_alpha_reg = j;
                    }
                    break;
                }
            }
        }
    }
    return (4 - min_color_reg) + (4 - min_alpha_reg);
}

void order_dag(int num, u32* dep, u32* full_dep, HSD_TExpDag* list, int depth,
                 int idx, u32 done_set, u32 ready_set, int* order, int* min,
                 int* min_order)
{
    int* sp8;
    int* spC;
    int* sp10;
    HSD_TExpDag* dag;
    int dep_bits;
    int blocked;
    int full_bits;
    int score;
    int i;

    done_set |= 1 << idx;
    ready_set &= ~(1 << idx);
    order[depth++] = (u8) idx;

    if (depth == num) {
        score = assign_reg(num, dep, list, order);
        if (score < *min) {
            *min = score;
            for (i = 0; i < num; i++) {
                min_order[i] = order[i];
            }
        }
    } else {
        {
            dep_bits = dep[idx];
            blocked = ready_set | dep_bits;
            full_bits = 0;
            for (i = 0; i < num; i++) {
                if (blocked & (1 << i)) {
                    full_bits |= full_dep[i];
                }
            }
        }
        dag = &list[idx];
        ready_set = blocked & ~full_bits;
        if (dag->nb_dep == 1 && (ready_set & dep_bits)) {
            sp8 = order;
            spC = min;
            sp10 = min_order;
            order_dag(num, dep, full_dep, list, depth, dag->depend[0]->idx,
                        done_set, ready_set, sp8, spC, sp10);
        } else {
            for (i = 0; i < num; i++) {
                if (ready_set & (1 << i)) {
                    sp8 = order;
                    spC = min;
                    sp10 = min_order;
                    order_dag(num, dep, full_dep, list, depth, i, done_set,
                                ready_set, sp8, spC, sp10);
                }
            }
        }
    }
}

/* HSD CalcDistance: walks the DAG and stores each node's distance from the
 * root.  Melee's indexed form (tevs[i]/dist[i], inner loop reusing i): the
 * explicit p/idx pointer form colours the self-inlined copies swapped. */
void CalcDistance(HSD_TExp** tevs, int* dist, HSD_TExp* tev, int num,
                  int depth)
{
    int i;

    for (i = 0; i < num; i++) {
        if (tevs[i] == tev) {
            if (dist[i] < depth) {
                dist[i] = depth;
                for (i = 0; i < 4; i++) {
                    if (tev->tev.c_in[i].type == 1) {
                        CalcDistance(tevs, dist, tev->tev.c_in[i].exp, num,
                                     depth + 1);
                    }
                    if (tev->tev.a_in[i].type == 1) {
                        CalcDistance(tevs, dist, tev->tev.a_in[i].exp, num,
                                     depth + 1);
                    }
                }
            }
            return;
        }
    }
}

/* HSD_TExpMakeDag: collects root's TEV sub-expressions, sorts them by
 * distance and fills the HSD_TExpDag list.  The count lives in num up to the
 * sort and in cnt afterwards (num is then reused as the dependency index):
 * the copy survives as a third value and that is what puts list in r31. */
#define HSD_TEXP_MAX_NUM 32
int HSD_TExpMakeDag(HSD_TExp* root, HSD_TExpDag* list)
{
    
    int n;
    int j;
    HSD_TExp** base;
    int i;
    int k;
    int l;
    int idx;
    int m;
    HSD_TExpDag* dag;
    int cnt;
    int num;
    HSD_TExp* tmpa;
    HSD_TExp* tmpb;
    int tmpc;
    HSD_TExp* tmpd;
    
    HSD_TExpDag* dep_entry;
    u8 dep_count2;
    HSD_TExpDag* dep_entry2;
    HSD_TExp* exps[HSD_TEXP_MAX_NUM];
    int dist[HSD_TEXP_MAX_NUM];

    HSD_ASSERTSTR("texpdag.c", 0xEE, HSD_TExpGetType(root) == HSD_TE_TEV, "HSD_TExpGetType(root) == HSD_TE_TEV");

    base = exps;
    n = 0;
    base[n++] = root;
    for (j = 0; j < n; j++) {
        HSD_ASSERTSTR("texpdag.c", 0xF6, j < HSD_TEXP_MAX_NUM, "j<HSD_TEXP_MAX_NUM");
        tmpa = base[j];
        for (i = 0; i < 4; i++) {
            if (tmpa->tev.c_in[i].type == HSD_TE_TEV) {
                for (k = 0; k < n; k++) {
                    if (base[k] == tmpa->tev.c_in[i].exp) {
                        break;
                    }
                }
                if (k >= n) {
                    exps[n++] = tmpa->tev.c_in[i].exp;
                }
            }
        }

        for (i = 0; i < 4; i++) {
            if (tmpa->tev.a_in[i].type == HSD_TE_TEV) {
                for (k = 0; k < n; k++) {
                    if (base[k] == tmpa->tev.a_in[i].exp) {
                        break;
                    }
                }
                if (k >= n) {
                    exps[n++] = tmpa->tev.a_in[i].exp;
                }
            }
        }
    }

    num = n;
    for (n = 0; n < num; n++) {
        dist[n] = -1;
    }

    CalcDistance(&exps[0], &dist[0], exps[0], num, 0);
    for (idx = 0; idx < num; idx++) {
        for (m = idx + 1; m < num; m++) {
            if (dist[m - 1] > dist[m]) {
                {
                    tmpb = exps[m - 1];
                    exps[m - 1] = exps[m];
                    exps[m] = tmpb;
                }

                {
                    tmpc = dist[m - 1];
                    dist[m - 1] = dist[m];
                    dist[m] = tmpc;
                }
            }
        }
    }

    cnt = num;
    for (j = cnt - 1; j >= 0; j--) {
        dag = &list[j];
        tmpd = exps[j];
        dag->idx = (u8) j;
        dag->nb_ref = 0;
        dag->nb_dep = 0;
        dag->tev = &tmpd->tev;
        for (idx = 0; idx < 4; idx++) {
            if (tmpd->tev.c_in[idx].type == HSD_TE_TEV) {
                for (num = j; num < cnt; num++) {
                    if (tmpd->tev.c_in[idx].exp == exps[num]) {
                        dep_entry = &list[num];
                        for (num = 0; num < dag->nb_dep; num++) {
                            if (dag->depend[num] == dep_entry) {
                                break;
                            }
                        }
                        if (num >= (int) dag->nb_dep) {
                            dag->depend[dag->nb_dep++] = dep_entry;
                            dep_entry->nb_ref++;
                        }
                        break;
                    }
                }
                HSD_ASSERTSTR("texpdag.c", 0x145, num < cnt, "l < num");
            }
        }

        for (idx = 0; idx < 4; idx++) {
            if (tmpd->tev.a_in[idx].type == HSD_TE_TEV) {
                for (num = j; num < cnt; num++) {
                    if (tmpd->tev.a_in[idx].exp == exps[num]) {
                        dep_count2 = dag->nb_dep;
                        dep_entry2 = &list[num];
                        for (num = 0; num < (int) dep_count2; num++) {
                            if (dag->depend[num] == dep_entry2) {
                                break;
                            }
                        }
                        if (num >= dag->nb_dep) {
                            dag->depend[dag->nb_dep++] = dep_entry2;
                            dep_entry2->nb_ref++;
                        }
                        break;
                    }
                }
                HSD_ASSERTSTR("texpdag.c", 0x15B, num < cnt, "l < num");
            }
        }
    }
    return cnt;
}

static inline void make_dependancy_mtx(int num, HSD_TExpDag* list, u32* dep_mtx)
{
    HSD_TExpDag* dag;
    int i, j;

    for (i = 0; i < num; i++) {
        dep_mtx[i] = 0;
        dag = &list[i];
        for (j = 0; j < dag->nb_dep; j++) {
            dep_mtx[i] |= 1 << dag->depend[j]->idx;
        }
    }
}

static inline void make_full_dependancy_mtx(int num, const u32* dep, u32* full)
{
    int i, j, k;
    bool changed;
    u32 bits;
    u32 flag;
    u32 old;

    for (i = 0; i < num; i++) {
        full[i] = dep[i];
    }
    do {
        changed = false;
        for (j = 0; j < num; j++) {
            flag = 1 << j;
            old = full[j];
            bits = old;
            for (k = 0; k < num; k++) {
                if ((flag & full[k]) != 0) {
                    u32 old = full[k];
                    full[k] |= bits;
                    if (old != full[k]) {
                        changed = true;
                    }
                }
            }
        }
    } while (changed != false);
}

void HSD_TExpSchedule(int num, HSD_TExpDag* list, HSD_TExp** result,
                      HSD_TExpRes* resource)
{
    static int c_in[4] = { GX_CC_C0, GX_CC_C1, GX_CC_C2, GX_CC_CPREV };
    static int a_in[4] = { GX_CC_A0, GX_CC_A1, GX_CC_A2, GX_CC_APREV };
    static int args[5] = { GX_CA_A0, GX_CA_A1, GX_CA_A2, GX_CA_APREV };

    u32 dep_mtx[32];
    u32 full_dep_matrix[32];
    u32 order[32];
    u32 min_order[32];

    int i, j;
    int min;

    min = 5;
    memset(min_order, 0, sizeof(min_order));
    make_dependancy_mtx(num, list, dep_mtx);
    make_full_dependancy_mtx(num, dep_mtx, full_dep_matrix);
    order_dag(num, dep_mtx, full_dep_matrix, list, 0, 0, 0, 0, (int*) order,
              &min, (int*) min_order);

    for (i = 0; i < num; i++) {
        result[i] = (HSD_TExp*) list[min_order[i]].tev;
        if (result[i]->tev.c_dst != 0xFF) {
            resource->reg[result[i]->tev.c_dst + 4].color = 3;

            for (j = 0; j < 4; j++) {
                if (HSD_TExpGetType(result[i]->tev.c_in[j].exp) == HSD_TE_TEV)
                {
                    if (result[i]->tev.c_in[j].sel == 1) {
                        result[i]->tev.c_in[j].arg =
                            c_in[result[i]->tev.c_in[j].exp->tev.c_dst];
                    } else {
                        result[i]->tev.c_in[j].arg =
                            a_in[result[i]->tev.c_in[j].exp->tev.a_dst];
                    }
                }
            }
        }
        if (result[i]->tev.a_dst != 0xFF) {
            resource->reg[result[i]->tev.a_dst + 4].alpha = 1;

            for (j = 0; j < 4; j++) {
                if (HSD_TExpGetType(result[i]->tev.a_in[j].exp) == HSD_TE_TEV)
                {
                    result[i]->tev.a_in[j].arg =
                        args[result[i]->tev.a_in[j].exp->tev.a_dst];
                }
            }
        }
    }
}

/* the cleared HSD_TEArg the Simplify* passes store (one 8-byte object with exp == NULL). */
__declspec(section ".sdata") HSD_TEArg var_texpClearedTEArg = { 0x00, 0x07, 0xFF };

int SimplifySrc(HSD_TExp* texp)
{
    int i;
    bool result;

    result = false;
    i = 0;

    for (; i < 4; i++) {
        if (texp->tev.c_in[i].type == HSD_TE_TEV) {
            HSD_TExp* src = texp->tev.c_in[i].exp;
            u8 sel = texp->tev.c_in[i].sel;
            if (HSD_TExpSimplify(src) != 0) {
                result = true;
            }
            if (sel == HSD_TE_RGB) {
                switch (src->tev.c_op) {
                case 0xFF:
                    HSD_TExpUnref(src, sel);
                    result = true;
                    texp->tev.c_in[i] = var_texpClearedTEArg;
                    break;
                case GX_TEV_ADD:
                    if (src->tev.c_in[0].sel == HSD_TE_0 &&
                        src->tev.c_in[1].sel == HSD_TE_0 &&
                        src->tev.c_bias == 0 && src->tev.c_scale == 0)
                    {
                        switch (src->tev.c_in[3].type) {
                        case HSD_TE_IMM:
                            texp->tev.c_in[i] = src->tev.c_in[3];
                            HSD_TExpRef(texp->tev.c_in[i].exp,
                                           texp->tev.c_in[i].sel);
                            HSD_TExpUnref(src, sel);
                            result = true;
                            break;
                        case HSD_TE_TEV:
                            if (i != 3 || src->tev.c_clamp == 0 ||
                                src->tev.c_range != 1)
                            {
                                texp->tev.c_in[i] = src->tev.c_in[3];
                                HSD_TExpRef(texp->tev.c_in[i].exp,
                                            texp->tev.c_in[i].sel);
                                HSD_TExpUnref(src, sel);
                                result = true;
                            }
                            break;
                        case HSD_TE_TEX:
                            if ((texp->tev.tex == NULL ||
                                 texp->tev.tex == src->tev.tex) &&
                                (texp->tev.tex_swap == 0xFF ||
                                 src->tev.tex_swap == 0xFF ||
                                 texp->tev.tex_swap == src->tev.tex_swap))
                            {
                                texp->tev.c_in[i] = src->tev.c_in[3];
                                texp->tev.tex = src->tev.tex;
                                if (texp->tev.tex_swap == 0xFF) {
                                    texp->tev.tex_swap = src->tev.tex_swap;
                                }
                                HSD_TExpUnref(src, sel);
                                result = true;
                            }
                            break;
                        case HSD_TE_RAS:
                            if ((texp->tev.chan == 0xFF ||
                                 texp->tev.chan == src->tev.chan) &&
                                (texp->tev.ras_swap == 0xFF ||
                                 src->tev.ras_swap == 0xFF ||
                                 texp->tev.ras_swap == src->tev.ras_swap))
                            {
                                texp->tev.c_in[i] = src->tev.c_in[3];
                                texp->tev.chan = src->tev.chan;
                                if (texp->tev.ras_swap == 0xFF) {
                                    texp->tev.ras_swap = src->tev.ras_swap;
                                }
                                HSD_TExpUnref(src, sel);
                                result = true;
                            }
                            break;
                        }
                    }
                    break;
                }
            } else {
                switch (src->tev.a_op) {
                case GX_TEV_ADD:
                    break;
                case 0xFF:
                    HSD_TExpUnref(src, sel);
                    result = true;
                    texp->tev.c_in[i] = var_texpClearedTEArg;
                    break;
                }
            }
        }
    }

    for (i = 0; i < 4; i++) {
        if (texp->tev.a_in[i].type == HSD_TE_TEV) {
            HSD_TExp* src = texp->tev.a_in[i].exp;
            u8 sel = texp->tev.a_in[i].sel;
            HSD_TExpSimplify(src);
            switch (src->tev.a_op) {
            case 0xFF:
                HSD_TExpUnref(src, sel);
                result = true;
                texp->tev.a_in[i] = var_texpClearedTEArg;
                break;
            case GX_TEV_ADD:
                if (src->tev.a_in[0].sel == HSD_TE_0 &&
                    src->tev.a_in[1].sel == HSD_TE_0 && src->tev.a_bias == 0 &&
                    src->tev.a_scale == 0)
                {
                    switch (src->tev.a_in[3].type) {
                    case HSD_TE_IMM:
                        texp->tev.a_in[i] = src->tev.a_in[3];
                        HSD_TExpRef(texp->tev.a_in[i].exp,
                                    texp->tev.a_in[i].sel);
                        HSD_TExpUnref(src, sel);
                        result = true;
                    case HSD_TE_TEV:
                        if (i != 3 || src->tev.a_clamp == 0 ||
                            src->tev.a_range != 1)
                        {
                            texp->tev.a_in[i] = src->tev.a_in[3];
                            HSD_TExpRef(texp->tev.a_in[i].exp,
                                        texp->tev.a_in[i].sel);
                            HSD_TExpUnref(src, sel);
                            result = true;
                        }
                        break;
                    case HSD_TE_TEX:
                        if (texp->tev.tex == NULL ||
                            texp->tev.tex == src->tev.tex)
                        {
                            texp->tev.a_in[i] = src->tev.a_in[3];
                            texp->tev.tex = src->tev.tex;
                            HSD_TExpUnref(src, sel);
                            result = true;
                        }
                        break;
                    case HSD_TE_RAS:
                        if (texp->tev.chan == 0xFF ||
                            texp->tev.chan == src->tev.chan)
                        {
                            texp->tev.a_in[i] = src->tev.a_in[3];
                            texp->tev.chan = src->tev.chan;
                            HSD_TExpUnref(src, sel);
                            result = true;
                        }
                        break;
                    }
                }
                break;
            }
        }
    }
    return result;
}

#define CLEAR_ARG(arg)                                                        \
    do {                                                                      \
        (arg) = var_texpClearedTEArg;                                             \
    } while (0)

int SimplifyThis(HSD_TExp* texp)
{
    int i;
    int color_tex;
    int alpha_tex;
    int color_ras;
    int alpha_ras;
    int result;
    int changed;
    int op;

    result = 0;
    do {
        color_tex = -1;
        alpha_tex = -1;
        color_ras = -1;
        alpha_ras = -1;

        for (i = 0; i < 4; i++) {
            switch (texp->tev.c_in[i].type) {
            case HSD_TE_TEX:
                color_tex = i;
                break;
            case HSD_TE_RAS:
                color_ras = i;
                break;
            }
            switch (texp->tev.a_in[i].type) {
            case HSD_TE_TEX:
                alpha_tex = i;
                break;
            case HSD_TE_RAS:
                alpha_ras = i;
                break;
            }
        }

        if (color_tex == -1 && alpha_tex == -1) {
            texp->tev.tex = NULL;
            texp->tev.tex_swap = 0xFF;
        }
        if (color_ras == -1 && alpha_ras == -1) {
            texp->tev.chan = 0xFF;
            texp->tev.ras_swap = 0xFF;
        }

        changed = 0;
        if (texp->tev.a_op == 0xFF || texp->tev.a_op == 0xE ||
            texp->tev.a_op == 0xF || texp->tev.a_op == 0 ||
            texp->tev.a_op == 1)
        {
            if (texp->tev.c_op != 0xFF && texp->tev.c_ref == 0) {
                texp->tev.c_op = 0xFF;
                for (i = 0; i < 4; i++) {
                    HSD_TExpUnref(texp->tev.c_in[i].exp,
                                  texp->tev.c_in[i].sel);
                    texp->tev.c_in[i] = var_texpClearedTEArg;
                }
                changed = 1;
            }

            switch (texp->tev.c_op) {
            case 0:
            case 1:
                if (texp->tev.c_in[2].sel == HSD_TE_0) {
                    if (texp->tev.c_in[1].sel != HSD_TE_0) {
                        HSD_TExpUnref(texp->tev.c_in[1].exp,
                                      texp->tev.c_in[1].sel);
                        changed = 1;
                        CLEAR_ARG(texp->tev.c_in[1]);
                    }
                    if (texp->tev.c_op == 0 &&
                        texp->tev.c_in[3].sel == HSD_TE_0)
                    {
                        changed = 1;
                        texp->tev.c_in[3] = texp->tev.c_in[0];
                        CLEAR_ARG(texp->tev.c_in[0]);
                        texp->tev.c_clamp = 1;
                    }
                }
                if (texp->tev.c_in[2].sel == HSD_TE_1) {
                    if (texp->tev.c_in[0].sel != HSD_TE_0) {
                        HSD_TExpUnref(texp->tev.c_in[0].exp,
                                      texp->tev.c_in[0].sel);
                        changed = 1;
                        CLEAR_ARG(texp->tev.c_in[0]);
                    }
                    if (texp->tev.c_op == 0 &&
                        texp->tev.c_in[3].sel == HSD_TE_0)
                    {
                        changed = 1;
                        texp->tev.c_in[3] = texp->tev.c_in[1];
                        CLEAR_ARG(texp->tev.c_in[1]);
                        CLEAR_ARG(texp->tev.c_in[2]);
                    }
                }
                if (texp->tev.c_in[0].sel == HSD_TE_0 &&
                    texp->tev.c_in[1].sel == HSD_TE_1)
                {
                    changed = 1;
                    texp->tev.c_in[0] = texp->tev.c_in[2];
                    CLEAR_ARG(texp->tev.c_in[1]);
                    CLEAR_ARG(texp->tev.c_in[2]);
                }
                if (texp->tev.c_in[0].sel == HSD_TE_0 &&
                    texp->tev.c_in[1].sel == HSD_TE_0 &&
                    texp->tev.c_in[3].sel == HSD_TE_0 && texp->tev.c_bias == 0)
                {
                    texp->tev.c_op = 0xFF;
                    HSD_TExpUnref(texp->tev.c_in[2].exp,
                                  texp->tev.c_in[2].sel);
                    changed = 1;
                    CLEAR_ARG(texp->tev.c_in[2]);
                }
                break;
            case 8:
            case 10:
            case 12:
            case 14:
                if (texp->tev.c_in[2].sel == HSD_TE_0) {
                    texp->tev.c_op = 0;
                    HSD_TExpUnref(texp->tev.c_in[0].exp,
                                  texp->tev.c_in[0].sel);
                    CLEAR_ARG(texp->tev.c_in[0]);
                    HSD_TExpUnref(texp->tev.c_in[1].exp,
                                  texp->tev.c_in[1].sel);
                    changed = 1;
                    CLEAR_ARG(texp->tev.c_in[1]);
                } else if (texp->tev.c_in[0].sel == HSD_TE_0) {
                    texp->tev.c_op = 0;
                    HSD_TExpUnref(texp->tev.c_in[1].exp,
                                  texp->tev.c_in[1].sel);
                    CLEAR_ARG(texp->tev.c_in[1]);
                    HSD_TExpUnref(texp->tev.c_in[2].exp,
                                  texp->tev.c_in[2].sel);
                    changed = 1;
                    CLEAR_ARG(texp->tev.c_in[2]);
                }
                break;
            case 9:
            case 11:
            case 13:
            case 15:
                if (texp->tev.c_in[2].sel == HSD_TE_0) {
                    texp->tev.c_op = 0;
                    HSD_TExpUnref(texp->tev.c_in[0].exp,
                                  texp->tev.c_in[0].sel);
                    CLEAR_ARG(texp->tev.c_in[0]);
                    HSD_TExpUnref(texp->tev.c_in[1].exp,
                                  texp->tev.c_in[1].sel);
                    changed = 1;
                    CLEAR_ARG(texp->tev.c_in[1]);
                } else if (texp->tev.c_in[0].sel == HSD_TE_0 &&
                           texp->tev.c_in[1].sel == HSD_TE_0)
                {
                    texp->tev.c_op = 0;
                    changed = 1;
                    texp->tev.c_in[0] = texp->tev.c_in[2];
                    CLEAR_ARG(texp->tev.c_in[2]);
                }
                break;
            }
        }

        if (texp->tev.a_op != 0xFF && texp->tev.a_ref == 0) {
            texp->tev.a_op = 0xFF;
            for (i = 0; i < 4; i++) {
                HSD_TExpUnref(texp->tev.a_in[i].exp, texp->tev.a_in[i].sel);
                CLEAR_ARG(texp->tev.a_in[i]);
            }
            changed = 1;
        }

        switch (texp->tev.a_op) {
        case 0:
        case 1:
            if (texp->tev.a_in[2].sel == HSD_TE_0) {
                if (texp->tev.a_in[1].sel != HSD_TE_0) {
                    HSD_TExpUnref(texp->tev.a_in[1].exp,
                                  texp->tev.a_in[1].sel);
                    changed = 1;
                    CLEAR_ARG(texp->tev.a_in[1]);
                }
                if (texp->tev.a_op == 0 && texp->tev.a_in[3].sel == HSD_TE_0) {
                    changed = 1;
                    texp->tev.a_in[3] = texp->tev.a_in[0];
                    CLEAR_ARG(texp->tev.a_in[0]);
                }
            }
            if (texp->tev.a_in[2].sel == HSD_TE_1) {
                if (texp->tev.a_in[0].sel != HSD_TE_0) {
                    HSD_TExpUnref(texp->tev.a_in[0].exp,
                                  texp->tev.a_in[0].sel);
                    changed = 1;
                    CLEAR_ARG(texp->tev.a_in[0]);
                }
                if (texp->tev.a_op == 0 && texp->tev.a_in[3].sel == HSD_TE_0) {
                    changed = 1;
                    texp->tev.a_in[3] = texp->tev.a_in[1];
                    CLEAR_ARG(texp->tev.a_in[1]);
                    CLEAR_ARG(texp->tev.a_in[2]);
                }
            }
            if (texp->tev.a_in[0].sel == HSD_TE_0 &&
                texp->tev.a_in[1].sel == HSD_TE_0 &&
                texp->tev.a_in[3].sel == HSD_TE_0)
            {
                texp->tev.a_op = 0xFF;
                changed = 1;
            }
            break;

        case 8:
        case 9:
        case 0xA:
        case 0xB:
        case 0xC:
        case 0xD:
            if (texp->tev.a_in[2].sel == HSD_TE_0) {
                texp->tev.a_op = 0;
                HSD_TExpUnref(texp->tev.a_in[0].exp, texp->tev.a_in[0].sel);
                CLEAR_ARG(texp->tev.a_in[0]);
                HSD_TExpUnref(texp->tev.a_in[1].exp, texp->tev.a_in[1].sel);
                changed = 1;
                CLEAR_ARG(texp->tev.a_in[1]);
            }
            break;

        case 0xE:
            if (texp->tev.a_in[2].sel == HSD_TE_0) {
                texp->tev.a_op = 0;
                HSD_TExpUnref(texp->tev.a_in[0].exp, texp->tev.a_in[0].sel);
                CLEAR_ARG(texp->tev.a_in[0]);
                HSD_TExpUnref(texp->tev.a_in[1].exp, texp->tev.a_in[1].sel);
                changed = 1;
                CLEAR_ARG(texp->tev.a_in[1]);
            } else if (texp->tev.a_in[0].sel == HSD_TE_0) {
                texp->tev.a_op = 0;
                HSD_TExpUnref(texp->tev.a_in[1].exp, texp->tev.a_in[1].sel);
                CLEAR_ARG(texp->tev.a_in[1]);
                HSD_TExpUnref(texp->tev.a_in[2].exp, texp->tev.a_in[2].sel);
                changed = 1;
                CLEAR_ARG(texp->tev.a_in[2]);
            }
            break;

        case 0xF:
            if (texp->tev.a_in[2].sel == HSD_TE_0) {
                texp->tev.a_op = 0;
                HSD_TExpUnref(texp->tev.a_in[0].exp, texp->tev.a_in[0].sel);
                CLEAR_ARG(texp->tev.a_in[0]);
                HSD_TExpUnref(texp->tev.a_in[1].exp, texp->tev.a_in[1].sel);
                changed = 1;
                CLEAR_ARG(texp->tev.a_in[1]);
            } else if (texp->tev.a_in[0].sel == HSD_TE_0 &&
                       texp->tev.a_in[1].sel == HSD_TE_0)
            {
                texp->tev.a_op = 0;
                changed = 1;
                texp->tev.a_in[0] = texp->tev.a_in[2];
                CLEAR_ARG(texp->tev.a_in[2]);
            }
            break;
        }

        if (changed != 0) {
            result = 1;
        }
    } while (changed != 0);

    return result;
}

/* KAR's SimplifyByMerge revision: six merge
 * cases.  The bias/scale helpers take their operands as parameters so the loads
 * happen before the switches, and the loop temporaries are block-scoped. */
static inline int TExpMergeConflict(HSD_TExp* a, HSD_TExp* b)
{
    if (a->tev.tex != NULL && b->tev.tex != NULL && a->tev.tex != b->tev.tex) {
        return 1;
    } else if (a->tev.chan != 0xFF && b->tev.chan != 0xFF && a->tev.chan != b->tev.chan) {
        return 1;
    } else {
        return 0;
    }
}

static inline int TExpHasKonstC(HSD_TExp* t)
{
    int k = 0;
    if (t->tev.c_in[0].type == HSD_TE_CNST || t->tev.c_in[1].type == HSD_TE_CNST ||
        t->tev.c_in[2].type == HSD_TE_CNST || t->tev.c_in[3].type == HSD_TE_CNST)
    {
        k = 1;
    }
    return k;
}

static inline int TExpHasKonstA(HSD_TExp* t)
{
    int k = 0;
    if (t->tev.a_in[0].type == HSD_TE_CNST || t->tev.a_in[1].type == HSD_TE_CNST ||
        t->tev.a_in[2].type == HSD_TE_CNST || t->tev.a_in[3].type == HSD_TE_CNST)
    {
        k = 1;
    }
    return k;
}

static inline int TExpScaleMul(u8 s)
{
    switch (s) {
    case 0:
        return 2;
    case 1:
        return 4;
    case 2:
        return 8;
    case 3:
        return 1;
    default:
        return 2;
    }
}

#define BIAS_OF(b, v)       \
    switch ((s32) (b)) {    \
    case 1:                 \
        v = 1;              \
        break;              \
    case 2:                 \
        v = -1;             \
        break;              \
    default:                \
        v = 0;              \
        break;              \
    }

#define BIAS_ADD(b, v)      \
    switch ((s32) (b)) {    \
    case 1:                 \
        v += 1;             \
        break;              \
    case 2:                 \
        v -= 1;             \
        break;              \
    }

static inline int TExpScaleProd(u8 a, u8 b)
{
    return TExpScaleMul(a) * TExpScaleMul(b) / 2;
}

static inline int TExpBiasSumNeg(u8 cb, int op, u8 ab)
{
    int v;
    BIAS_OF(cb, v);
    if (op == 1) {
        v = -v;
    }
    BIAS_ADD(ab, v);
    return v;
}

static inline int TExpBiasSum(u8 cb, u8 ab)
{
    int v;
    BIAS_OF(cb, v);
    BIAS_ADD(ab, v);
    return v;
}

#define BIAS_PACK(v, out, ok) \
    switch (v) {              \
    case 0:                   \
        out = 0;              \
        ok = 1;               \
        break;                \
    case 1:                   \
        out = 1;              \
        ok = 1;               \
        break;                \
    case -1:                  \
        out = 2;              \
        ok = 1;               \
        break;                \
    default:                  \
        ok = 0;               \
        break;                \
    }

static inline int TExpScalePack(int m, u8* out)
{
    switch (m) {
    case 1:
        *out = 3;
        break;
    case 2:
        *out = 0;
        break;
    case 4:
        *out = 1;
        break;
    case 8:
        *out = 2;
        break;
    default:
        return 0;
    }
    return 1;
}

#define SCALE_PACK(m, out, ok) ok = TExpScalePack(m, &out)

#define MERGE_FILL(a, c)                     \
    if (a->tev.tex == NULL) {                \
        a->tev.tex = c->tev.tex;             \
    }                                        \
    if (a->tev.chan == 0xFF) {               \
        a->tev.chan = c->tev.chan;           \
    }                                        \
    if (a->tev.tex_swap == 0xFF) {           \
        a->tev.tex_swap = c->tev.tex_swap;   \
    }                                        \
    if (a->tev.ras_swap == 0xFF) {           \
        a->tev.ras_swap = c->tev.ras_swap;   \
    }

int SimplifyByMerge(HSD_TExp* texp)
{
    HSD_TExp* child;
    int result;
    int merged;
    int i;
    int bias;
    int ok;
    u8 sel;
    u8 nbias;
    u8 nscale;
    HSD_TEArg tmp_arg;

    result = 0;
    do {
        merged = 0;

        /* colour: fold a TEV child at c_in[0] (or c_in[3], swapped in) */
        if ((texp->tev.c_op == 0 || texp->tev.c_op == 1) && texp->tev.c_in[2].sel == HSD_TE_0) {
            child = texp->tev.c_in[0].exp;
            sel = texp->tev.c_in[0].sel;
            if (texp->tev.c_in[0].type == HSD_TE_TEV && texp->tev.c_in[0].sel == HSD_TE_RGB &&
                child->tev.c_range == 0 && child->tev.c_in[3].sel == HSD_TE_0 &&
                !TExpMergeConflict(texp, child) &&
                !(TExpHasKonstC(texp) && TExpHasKonstC(child)))
            {
                goto merge_c0;
            }
            child = texp->tev.c_in[3].exp;
            sel = texp->tev.c_in[3].sel;
            if (texp->tev.c_op == 0 && texp->tev.c_in[3].type == HSD_TE_TEV && texp->tev.c_in[3].sel == HSD_TE_RGB &&
                child->tev.c_range == 0 && child->tev.c_in[3].sel == HSD_TE_0 &&
                !TExpMergeConflict(texp, child) &&
                !(TExpHasKonstC(texp) && TExpHasKonstC(child)))
            {
                if (texp->tev.c_in[0].type == HSD_TE_TEV) {
                    if (texp->tev.c_in[0].sel == HSD_TE_RGB) {
                        if (texp->tev.c_in[0].exp->tev.c_range != 0 && texp->tev.c_in[0].exp->tev.c_clamp != 1) {
                            goto skip_c0;
                        }
                    } else if (texp->tev.c_in[0].exp->tev.a_range != 0 && texp->tev.c_in[0].exp->tev.a_clamp != 1) {
                        goto skip_c0;
                    }
                }
                {
                    tmp_arg = texp->tev.c_in[0];
                    texp->tev.c_in[0] = texp->tev.c_in[3];
                    texp->tev.c_in[3] = tmp_arg;
                merge_c0:
                    if (child->tev.c_scale == 0) {
                        bias = TExpBiasSumNeg(child->tev.c_bias, texp->tev.c_op, texp->tev.c_bias);
                        BIAS_PACK(bias, nbias, ok);
                        if (ok) {
                            nscale = texp->tev.c_scale;
                            goto tail_c0;
                        }
                    } else if (texp->tev.c_in[3].sel == HSD_TE_0 && texp->tev.c_bias == 0) {
                        SCALE_PACK(TExpScaleProd(texp->tev.c_scale, child->tev.c_scale), nscale, ok);
                        if (ok) {
                            nbias = child->tev.c_bias;
                        tail_c0:
                            if (texp->tev.c_op == 1) {
                                texp->tev.c_op = child->tev.c_op == 0;
                            } else {
                                texp->tev.c_op = child->tev.c_op;
                            }
                            for (i = 0; i < 3; i++) {
                                texp->tev.c_in[i] = child->tev.c_in[i];
                                HSD_TExpRef(texp->tev.c_in[i].exp, texp->tev.c_in[i].sel);
                            }
                            texp->tev.c_bias = nbias;
                            texp->tev.c_scale = nscale;
                            HSD_TExpUnref(child, sel);
                            MERGE_FILL(texp, child);
                            merged = 1;
                        }
                    }
                }
            }
        }

    skip_c0:
        /* colour: fold a TEV child at c_in[3] */
        child = texp->tev.c_in[3].exp;
        sel = texp->tev.c_in[3].sel;
        if (texp->tev.c_in[3].type == HSD_TE_TEV && sel == HSD_TE_RGB &&
            !TExpMergeConflict(texp, child) &&
            !(TExpHasKonstC(texp) && TExpHasKonstC(child)))
        {
            if (child->tev.c_range != 0 && child->tev.c_clamp == 1) {
                if (texp->tev.c_in[0].sel == HSD_TE_0 && texp->tev.c_in[2].sel == HSD_TE_0 &&
                    texp->tev.c_bias == 0 && texp->tev.c_scale != 3)
                {
                    SCALE_PACK(TExpScaleProd(texp->tev.c_scale, child->tev.c_scale), nscale, ok);
                    if (ok) {
                        merged = 1;
                        texp->tev.c_bias = child->tev.c_bias;
                        texp->tev.c_scale = nscale;
                        if (texp->tev.c_clamp != 1) {
                            texp->tev.c_clamp = child->tev.c_clamp;
                        }
                        MERGE_FILL(texp, child);
                        for (i = 0; i < 4; i++) {
                            HSD_TExp* old_exp = texp->tev.c_in[i].exp;
                            u8 old_sel = texp->tev.c_in[i].sel;
                            texp->tev.c_in[i] = child->tev.c_in[i];
                            HSD_TExpRef(texp->tev.c_in[i].exp, texp->tev.c_in[i].sel);
                            HSD_TExpUnref(old_exp, old_sel);
                        }
                    }
                }
            } else if (texp->tev.a_op == 0xFF || texp->tev.a_op == 0xE || texp->tev.a_op == 0xF ||
                       texp->tev.a_op <= 1 ||
                       (child->tev.c_in[0].sel == HSD_TE_0 && child->tev.c_in[1].sel == HSD_TE_0 &&
                        child->tev.c_in[2].sel == HSD_TE_0))
            {
                if (child->tev.c_scale == 0) {
                    if ((texp->tev.c_in[0].sel == HSD_TE_0 && texp->tev.c_in[2].sel == HSD_TE_0) ||
                        (child->tev.c_in[0].sel == HSD_TE_0 && child->tev.c_in[2].sel == HSD_TE_0))
                    {
                        bias = TExpBiasSum(child->tev.c_bias, texp->tev.c_bias);
                        BIAS_PACK(bias, nbias, ok);
                        if (ok) {
                            nscale = texp->tev.c_scale;
                            goto tail_c3;
                        }
                    }
                } else if (texp->tev.c_in[0].sel == HSD_TE_0 && texp->tev.c_in[1].sel == HSD_TE_0 &&
                           texp->tev.c_in[2].sel == HSD_TE_0 && texp->tev.c_bias == 0)
                {
                    SCALE_PACK(TExpScaleProd(texp->tev.c_scale, child->tev.c_scale), nscale, ok);
                    if (ok) {
                        nbias = child->tev.c_bias;
                    tail_c3:
                        merged = 1;
                        texp->tev.c_in[3] = child->tev.c_in[3];
                        HSD_TExpRef(texp->tev.c_in[3].exp, texp->tev.c_in[3].sel);
                        texp->tev.c_bias = nbias;
                        texp->tev.c_scale = nscale;
                        MERGE_FILL(texp, child);
                        if (child->tev.c_in[0].sel != HSD_TE_0 || child->tev.c_in[1].sel != HSD_TE_0 ||
                            child->tev.c_in[2].sel != HSD_TE_0)
                        {
                            for (i = 0; i < 3; i++) {
                                HSD_TExp* old_exp = texp->tev.c_in[i].exp;
                                u8 old_sel = texp->tev.c_in[i].sel;
                                texp->tev.c_in[i] = child->tev.c_in[i];
                                HSD_TExpRef(texp->tev.c_in[i].exp, texp->tev.c_in[i].sel);
                                HSD_TExpUnref(old_exp, old_sel);
                            }
                        }
                        HSD_TExpUnref(child, sel);
                    }
                }
            }
        }

        /* alpha: fold a TEV child at a_in[0] (or a_in[3], swapped in) */
        if ((texp->tev.a_op == 0 || texp->tev.a_op == 1) && texp->tev.a_in[2].sel == HSD_TE_0) {
            child = texp->tev.a_in[0].exp;
            sel = texp->tev.a_in[0].sel;
            if (texp->tev.a_in[0].type == HSD_TE_TEV &&
                child->tev.a_range == 0 && child->tev.a_in[3].sel == HSD_TE_0 &&
                !TExpMergeConflict(texp, child) &&
                !(TExpHasKonstA(texp) && TExpHasKonstA(child)))
            {
                goto merge_a0;
            }
            child = texp->tev.a_in[3].exp;
            sel = texp->tev.a_in[3].sel;
            if (texp->tev.a_op == 0 && texp->tev.a_in[3].type == HSD_TE_TEV &&
                child->tev.a_range == 0 && child->tev.a_in[3].sel == HSD_TE_0 &&
                !TExpMergeConflict(texp, child) &&
                !(TExpHasKonstA(child) && TExpHasKonstA(child)))
            {
                if (texp->tev.a_in[0].type != HSD_TE_TEV ||
                    texp->tev.a_in[0].exp->tev.a_range == 0 || texp->tev.a_in[0].exp->tev.a_clamp == 1)
                {
                    tmp_arg = texp->tev.a_in[0];
                    texp->tev.a_in[0] = texp->tev.a_in[3];
                    texp->tev.a_in[3] = tmp_arg;
                merge_a0:
                    if (child->tev.a_scale == 0) {
                        bias = TExpBiasSumNeg(child->tev.a_bias, texp->tev.a_op, texp->tev.a_bias);
                        BIAS_PACK(bias, nbias, ok);
                        if (ok) {
                            nscale = texp->tev.a_scale;
                            goto tail_a0;
                        }
                    } else if (texp->tev.a_in[3].sel == HSD_TE_0 && texp->tev.a_bias == 0) {
                        SCALE_PACK(TExpScaleProd(texp->tev.a_scale, child->tev.a_scale), nscale, ok);
                        if (ok) {
                            nbias = child->tev.a_bias;
                        tail_a0:
                            if (texp->tev.a_op == 1) {
                                texp->tev.a_op = child->tev.a_op == 0;
                            } else {
                                texp->tev.a_op = child->tev.a_op;
                            }
                            for (i = 0; i < 3; i++) {
                                texp->tev.a_in[i] = child->tev.a_in[i];
                                HSD_TExpRef(texp->tev.a_in[i].exp, texp->tev.a_in[i].sel);
                            }
                            texp->tev.a_bias = nbias;
                            texp->tev.a_scale = nscale;
                            HSD_TExpUnref(child, sel);
                            MERGE_FILL(texp, child);
                            merged = 1;
                        }
                    }
                }
            }
        }

        /* alpha: fold a TEV child at a_in[3] */
        child = texp->tev.a_in[3].exp;
        sel = texp->tev.a_in[3].sel;
        if (texp->tev.a_in[3].type == HSD_TE_TEV &&
            !TExpMergeConflict(texp, child) &&
            !(TExpHasKonstA(texp) && TExpHasKonstA(child)))
        {
            if (child->tev.a_range != 0 && child->tev.a_clamp == 1) {
                if (texp->tev.a_in[0].sel == HSD_TE_0 && texp->tev.a_in[2].sel == HSD_TE_0 &&
                    texp->tev.a_bias == 0 && texp->tev.a_scale != 3)
                {
                    SCALE_PACK(TExpScaleProd(texp->tev.a_scale, child->tev.a_scale), nscale, ok);
                    if (ok) {
                        merged = 1;
                        texp->tev.a_bias = child->tev.a_bias;
                        texp->tev.a_scale = nscale;
                        if (texp->tev.a_clamp != 1) {
                            texp->tev.a_clamp = child->tev.a_clamp;
                        }
                        MERGE_FILL(texp, child);
                        for (i = 0; i < 4; i++) {
                            HSD_TExp* old_exp = texp->tev.a_in[i].exp;
                            u8 old_sel = texp->tev.a_in[i].sel;
                            texp->tev.a_in[i] = child->tev.a_in[i];
                            HSD_TExpRef(texp->tev.a_in[i].exp, texp->tev.a_in[i].sel);
                            HSD_TExpUnref(old_exp, old_sel);
                        }
                    }
                }
            } else {
                if (child->tev.a_scale == 0) {
                    if ((texp->tev.a_in[0].sel == HSD_TE_0 && texp->tev.a_in[2].sel == HSD_TE_0) ||
                        (child->tev.a_in[0].sel == HSD_TE_0 && child->tev.a_in[2].sel == HSD_TE_0))
                    {
                        bias = TExpBiasSum(child->tev.a_bias, texp->tev.a_bias);
                        BIAS_PACK(bias, nbias, ok);
                        if (ok) {
                            nscale = texp->tev.a_scale;
                            goto tail_a3;
                        }
                    }
                } else if (texp->tev.a_in[0].sel == HSD_TE_0 && texp->tev.a_in[1].sel == HSD_TE_0 &&
                           texp->tev.a_in[2].sel == HSD_TE_0 && texp->tev.a_bias == 0)
                {
                    SCALE_PACK(TExpScaleProd(texp->tev.a_scale, child->tev.a_scale), nscale, ok);
                    if (ok) {
                        nbias = child->tev.a_bias;
                    tail_a3:
                        merged = 1;
                        texp->tev.a_in[3] = child->tev.a_in[3];
                        HSD_TExpRef(texp->tev.a_in[3].exp, texp->tev.a_in[3].sel);
                        texp->tev.a_bias = nbias;
                        texp->tev.a_scale = nscale;
                        MERGE_FILL(texp, child);
                        if (child->tev.a_in[0].sel != HSD_TE_0 || child->tev.a_in[1].sel != HSD_TE_0 ||
                            child->tev.a_in[2].sel != HSD_TE_0)
                        {
                            for (i = 0; i < 3; i++) {
                                HSD_TExp* old_exp = texp->tev.a_in[i].exp;
                                u8 old_sel = texp->tev.a_in[i].sel;
                                texp->tev.a_in[i] = child->tev.a_in[i];
                                HSD_TExpRef(texp->tev.a_in[i].exp, texp->tev.a_in[i].sel);
                                HSD_TExpUnref(old_exp, old_sel);
                            }
                        }
                        HSD_TExpUnref(child, sel);
                    }
                }
            }
        }

        if (merged != 0) {
            result = 1;
        }
    } while (merged != 0);

    return result;
}

static void CalcTevRange(HSD_TExp* texp)
{
    int range;
    int i;

    range = 0;
    if (texp->tev.c_in[3].sel != HSD_TE_0) {
        switch (HSD_TExpGetType(texp->tev.c_in[3].exp)) {
        case HSD_TE_TEV:
            if (texp->tev.c_in[3].sel == HSD_TE_RGB) {
                HSD_TExp* src = texp->tev.c_in[3].exp;
                if (src->tev.c_clamp != 1 && src->tev.c_range == 1) {
                    texp->tev.c_range = 1;
                    goto alpha;
                }
                range = 0x100;
            } else {
                HSD_TExp* src = texp->tev.c_in[3].exp;
                if (src->tev.a_clamp != 1 && src->tev.a_range == 1) {
                    texp->tev.c_range = 1;
                    goto alpha;
                }
                range = 0x100;
            }
            break;
        default:
            range = 0x100;
            break;
        }
    }
    for (i = 0; i < 3; i++) {
        if (texp->tev.c_in[i].sel != HSD_TE_0) {
            if (texp->tev.c_op == GX_TEV_SUB) {
                texp->tev.c_range = 1;
                goto alpha;
            }
            range += 0x100;
            break;
        }
    }
    switch (texp->tev.c_bias) {
    case 1:
        range += 0x80;
        break;
    case 2:
        texp->tev.c_range = 1;
        goto alpha;
    }
    switch (texp->tev.c_scale) {
    case 1:
        range *= 2;
        break;
    case 2:
        range *= 4;
        break;
    case 3:
        range /= 2;
        break;
    }
    texp->tev.c_range = 0x100 < range;

alpha:
    range = 0;
    if (texp->tev.a_in[3].sel != HSD_TE_0) {
        switch (HSD_TExpGetType(texp->tev.a_in[3].exp)) {
        case HSD_TE_TEV: {
            HSD_TExp* src = texp->tev.a_in[3].exp;
            if (src->tev.a_clamp != 1 && src->tev.a_range == 1) {
                texp->tev.a_range = 1;
                return;
            }
            range = 0x100;
        } break;
        default:
            range = 0x100;
            break;
        }
    }
    for (i = 0; i < 3; i++) {
        if (texp->tev.a_in[i].sel != HSD_TE_0) {
            if (texp->tev.a_op == GX_TEV_SUB) {
                texp->tev.a_range = 1;
                return;
            }
            range += 0x100;
            break;
        }
    }
    switch (texp->tev.a_bias) {
    case 1:
        range += 0x80;
        break;
    case 2:
        texp->tev.a_range = 1;
        return;
    }
    switch (texp->tev.a_scale) {
    case 1:
        range *= 2;
        break;
    case 2:
        range *= 4;
        break;
    case 3:
        range /= 2;
        break;
    }
    texp->tev.a_range = 0x100 < range;
}

int HSD_TExpSimplify(void* texp_)
{
    HSD_TExp* texp = texp_;
    int res = false;

    if (HSD_TExpGetType(texp) != HSD_TE_TEV) {
        return false;
    }
    if (SimplifySrc(texp) != 0) {
        res = true;
    }
    if (SimplifyThis(texp) != 0) {
        res = true;
    }
    if (SimplifyByMerge(texp) != 0) {
        res = true;
    }
    CalcTevRange(texp);
    return res;
}

int HSD_TExpSimplify2(void* texp_)
{
/// @todo Redundant cast and assignment matches
    HSD_TExp* texp = texp_;
    HSD_TExp* src_exp;
    u8 src_sel;
    int i;

    for (i = 0; i < 4; i++) {
        src_exp = texp->tev.c_in[i].exp;
        src_sel = texp->tev.c_in[i].sel;
        if (texp->tev.c_in[i].type == HSD_TE_TEV && src_sel == 1 &&
            IsThroughColor(src_exp))
        {
            switch (src_exp->tev.c_in[3].type) {
            case HSD_TE_KONST:
                if (texp->tev.kcsel == 0xFF) {
                    texp->tev.kcsel = src_exp->tev.kcsel;
                } else if (texp->tev.kcsel != src_exp->tev.kcsel) {
                    break;
                }
                /* fallthrough */
            case HSD_TE_IMM:
                texp->tev.c_in[i] = src_exp->tev.c_in[3];
                HSD_TExpRef(texp->tev.c_in[i].exp, texp->tev.c_in[i].sel);
                HSD_TExpUnref(src_exp, src_sel);
                break;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        src_exp = texp->tev.a_in[i].exp;
        src_sel = texp->tev.a_in[i].sel;
        if (texp->tev.a_in[i].type == HSD_TE_TEV && IsThroughAlpha(src_exp)) {
            switch (src_exp->tev.a_in[3].type) {
            case HSD_TE_KONST:
                if (texp->tev.kasel == 0xFF) {
                    texp->tev.kasel = src_exp->tev.kasel;
                } else if (texp->tev.kasel != src_exp->tev.kasel) {
                    break;
                }
                /* fallthrough */
            case HSD_TE_IMM:
                texp->tev.a_in[i] = src_exp->tev.a_in[3];
                HSD_TExpRef(texp->tev.a_in[i].exp, texp->tev.a_in[i].sel);
                HSD_TExpUnref(src_exp, src_sel);
                break;
            }
        }
    }
    return 0;
}
