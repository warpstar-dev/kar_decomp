#include "types.h"
#include "msl/math_ppc.h"

#include "sysdolphin/baselib/hsdtypes.h"

#include "sysdolphin/baselib/debug.h"

#include "sysdolphin/baselib/random.h"

#include "dolphin/os/OSError.h"

#include "msl/math.h"

#include "sysdolphin/baselib/bytecode.h"

#include "sysdolphin/baselib/list.h"
#include "msl/trig_inline.h"

typedef union {
    void* p;
    int i;
    f32 f;
} ByteCodeVal;


#define BC_DEG_TO_RAD 0.017453292519943295

#define BC_RAD_TO_DEG 57.29577951308232

#define STACK_STR "stack\0\0"

#define BC_ASSERT_MSG(line, cond, msg) \
    ((cond) ? ((void) 0) : __assert("bytecode.c", line, msg))

static inline f32 bc_atan2(f32 y, f32 x)
{
    if (0.0f == x) {
        return y >= 0.0f ? 1.5707964F : -1.5707964F;
    }
    return (f32) atan2(y, x);
}

float HSD_ByteCodeEval(u8* bytecode, f32* args, s32 nb_args)
{
    HSD_SList* stack;
    int i;
    u8 last_command;
    s32 operand_count;
    u32 operand;
    HSD_SList* list;
    f32 fv, f0, f1;
    s32 d0, d1;

    stack = NULL;
    operand_count = 0;

    if (bytecode == NULL) {
        return 0.0f;
    }

    for (;;) {
        if (operand_count > 0) {
            operand_count--;
            operand = (operand << 8) | (*bytecode & 0xFF);
            bytecode++;

            if (operand_count != 0) {
                continue;
            }

            switch (last_command) {
            case 2:
                HSD_ASSERT(281, operand < nb_args);
                stack = HSD_SListAllocAndPrepend(
                    stack, (void*) ((ByteCodeVal*) &args[operand])->i);
                break;
            case 5:
                for (i = 0; i < operand; i++) {
                    stack = HSD_SListRemove(stack);
                }
                break;
            case 0x3C: {
                list = stack;
                i = 0;
                while (list != NULL && i < operand) {
                    list = list->next;
                    i++;
                }
                if (list == NULL) {
                    OSReport("specified stack doesn't exist (%d).\n", operand);
                    HSD_Panic("bytecode.c", 299, "");
                } else {
                    stack = HSD_SListAllocAndPrepend(stack, list->data);
                }
                break;
            }
            case 3:
                BC_ASSERT_MSG(307, stack, STACK_STR);
                if ((int) stack->data != 0) {
                    bytecode += operand;
                }
                stack = HSD_SListRemove(stack);
                break;
            case 4:
                bytecode += operand;
                break;
            case 6:
                stack = HSD_SListAllocAndPrepend(stack, (void*) operand);
                break;
            case 0xFF:
                HSD_Panic("bytecode.c", 0x143, "not yet implemented.\n");
                /* fallthrough */
            default:
                HSD_Panic("bytecode.c", 0x146, "unexpected byte code.\n");
                break;
            }
            continue;
        }

        last_command = *bytecode++;
        switch (last_command) {
        case 0:
            break;
        case 1:
            BC_ASSERT_MSG(339, stack, STACK_STR);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            while (stack != NULL) {
                stack = HSD_SListRemove(stack);
            }
            return f0;
        case 5:
        case 0x3C:
        case 0xFF:
            operand_count = 1;
            operand = 0;
            break;
        case 2:
        case 3:
        case 4:
            operand_count = 2;
            operand = 0;
            break;
        case 6:
            operand_count = 4;
            operand = 0;
            break;
        case 7:
            BC_ASSERT_MSG(376, stack, STACK_STR);
            {
                ((ByteCodeVal*) &stack->data)->i =
                    (int) ((ByteCodeVal*) &stack->data)->f;
            }
            break;
        case 8:
            BC_ASSERT_MSG(381, stack, STACK_STR);
            {
                fv = (f32) ((ByteCodeVal*) &stack->data)->i;
                stack->data = *(void**) &fv;
            }
            break;
        case 9:
            BC_ASSERT_MSG(387, stack, STACK_STR);
            fv = -(((ByteCodeVal*) &stack->data)->f);
            stack->data = *(void**) &fv;
            break;
        case 0x0A:
            BC_ASSERT_MSG(393, stack, STACK_STR);
            ((ByteCodeVal*) &stack->data)->i =
                -((ByteCodeVal*) &stack->data)->i;
            break;
        case 0x0B:
            BC_ASSERT_MSG(399, stack, STACK_STR);
            ((ByteCodeVal*) &stack->data)->i = HSD_Randi(2);
            break;
        case 0x0C:
            BC_ASSERT_MSG(405, stack, STACK_STR);
            fv = HSD_Randf();
            stack->data = *(void**) &fv;
            break;
        case 0x0D:
            BC_ASSERT_MSG(411, stack, STACK_STR);
            fv = bytecode_sin(
                (f32) (BC_DEG_TO_RAD * (f64) ((ByteCodeVal*) &stack->data)->f));
            stack->data = *(void**) &fv;
            break;
        case 0x0E:
            BC_ASSERT_MSG(417, stack, STACK_STR);
            fv = bytecode_cos(
                (f32) (BC_DEG_TO_RAD * (f64) ((ByteCodeVal*) &stack->data)->f));
            stack->data = *(void**) &fv;
            break;
        case 0x0F:
            BC_ASSERT_MSG(423, stack, STACK_STR);
            fv = (f32) tan(
                (f32) (BC_DEG_TO_RAD * (f64) ((ByteCodeVal*) &stack->data)->f));
            stack->data = *(void**) &fv;
            break;
        case 0x10:
            BC_ASSERT_MSG(429, stack, STACK_STR);
            fv = (f32) (BC_RAD_TO_DEG *
                        (f32) asin(((ByteCodeVal*) &stack->data)->f));
            stack->data = *(void**) &fv;
            break;
        case 0x11:
            BC_ASSERT_MSG(435, stack, STACK_STR);
            fv = (f32) (BC_RAD_TO_DEG *
                        (f32) acos(((ByteCodeVal*) &stack->data)->f));
            stack->data = *(void**) &fv;
            break;
        case 0x12:
            BC_ASSERT_MSG(441, stack, STACK_STR);
            fv = (f32) (BC_RAD_TO_DEG *
                        (f32) atan(((ByteCodeVal*) &stack->data)->f));
            stack->data = *(void**) &fv;
            break;
        case 0x13:
            BC_ASSERT_MSG(447, stack, STACK_STR);
            fv = (f32) log(((ByteCodeVal*) &stack->data)->f);
            stack->data = *(void**) &fv;
            break;
        case 0x14:
            BC_ASSERT_MSG(453, stack, STACK_STR);
            fv = (f32) exp(((ByteCodeVal*) &stack->data)->f);
            stack->data = *(void**) &fv;
            break;
        case 0x15:
            BC_ASSERT_MSG(459, stack, STACK_STR);
            if (((ByteCodeVal*) &stack->data)->f < 0.0f) {
                fv = -(((ByteCodeVal*) &stack->data)->f);
                stack->data = *(void**) &fv;
            }
            break;
        case 0x28:
            BC_ASSERT_MSG(467, stack, STACK_STR);
            {
                d0 = ((ByteCodeVal*) &stack->data)->i;
                if (d0 < 0) {
                    ((ByteCodeVal*) &stack->data)->i = -d0;
                }
            }
            break;
        case 0x16:
            BC_ASSERT_MSG(474, stack, STACK_STR);
            fv = sqrtf(((ByteCodeVal*) &stack->data)->f);
            stack->data = *(void**) &fv;
            break;
        case 0x31:
            BC_ASSERT_MSG(480, stack, STACK_STR);
            stack->data = (void*) !(s32) stack->data;
            break;
        case 0x17:
            BC_ASSERT_MSG(501, stack, STACK_STR);
            HSD_ASSERT(501, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            fv = ((ByteCodeVal*) &stack->data)->f + f0;
            stack->data = *(void**) &fv;
            break;
        case 0x18:
            BC_ASSERT_MSG(507, stack, STACK_STR);
            HSD_ASSERT(507, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            fv = ((ByteCodeVal*) &stack->data)->f - f0;
            stack->data = *(void**) &fv;
            break;
        case 0x19:
            BC_ASSERT_MSG(513, stack, STACK_STR);
            HSD_ASSERT(513, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            fv = ((ByteCodeVal*) &stack->data)->f * f0;
            stack->data = *(void**) &fv;
            break;
        case 0x1A:
            BC_ASSERT_MSG(519, stack, STACK_STR);
            HSD_ASSERT(519, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            fv = ((ByteCodeVal*) &stack->data)->f / f0;
            stack->data = *(void**) &fv;
            break;
        case 0x1B:
            BC_ASSERT_MSG(525, stack, STACK_STR);
            HSD_ASSERT(525, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            fv = (f32) fmod(
                ((ByteCodeVal*) &stack->data)->f, f0);
            stack->data = *(void**) &fv;
            break;
        case 0x1C:
            BC_ASSERT_MSG(531, stack, STACK_STR);
            HSD_ASSERT(531, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i + d1);
            break;
        case 0x1D:
            BC_ASSERT_MSG(536, stack, STACK_STR);
            HSD_ASSERT(536, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i - d1);
            break;
        case 0x1E:
            BC_ASSERT_MSG(541, stack, STACK_STR);
            HSD_ASSERT(541, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i * d1);
            break;
        case 0x1F:
            BC_ASSERT_MSG(546, stack, STACK_STR);
            HSD_ASSERT(546, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i / d1);
            break;
        case 0x20:
            BC_ASSERT_MSG(551, stack, STACK_STR);
            HSD_ASSERT(551, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            d0 = ((ByteCodeVal*) &stack->data)->i;
            ((ByteCodeVal*) &stack->data)->i = (d0 % d1);
            break;
        case 0x21:
            BC_ASSERT_MSG(556, stack, STACK_STR);
            HSD_ASSERT(556, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            fv = (f32) pow(((ByteCodeVal*) &stack->data)->f, f0);
            stack->data = *(void**) &fv;
            break;
        case 0x22:
            BC_ASSERT_MSG(562, stack, STACK_STR);
            HSD_ASSERT(562, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            if (((ByteCodeVal*) &stack->data)->f > f0) {
                stack->data = *(void**) &f0;
            }
            break;
        case 0x23:
            BC_ASSERT_MSG(569, stack, STACK_STR);
            HSD_ASSERT(569, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            if (((ByteCodeVal*) &stack->data)->f < f0) {
                stack->data = *(void**) &f0;
            }
            break;
        case 0x24:
            BC_ASSERT_MSG(576, stack, STACK_STR);
            HSD_ASSERT(576, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            if (((ByteCodeVal*) &stack->data)->i > d1) {
                ((ByteCodeVal*) &stack->data)->i = d1;
            }
            break;
        case 0x25:
            BC_ASSERT_MSG(583, stack, STACK_STR);
            HSD_ASSERT(583, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            if (((ByteCodeVal*) &stack->data)->i < d1) {
                ((ByteCodeVal*) &stack->data)->i = d1;
            }
            break;
        case 0x26: {
            f32 result;
            BC_ASSERT_MSG(590, stack, STACK_STR);
            HSD_ASSERT(590, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            result = bc_atan2(((ByteCodeVal*) &stack->data)->f, f0);
            fv = (f32) (BC_RAD_TO_DEG * result);
            stack->data = *(void**) &fv;
            break;
        }
        case 0x33:
            BC_ASSERT_MSG(596, stack, STACK_STR);
            HSD_ASSERT(596, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            f1 = ((ByteCodeVal*) &stack->data)->f;
            ((ByteCodeVal*) &stack->data)->i = (f1 < f0);
            break;
        case 0x34:
            BC_ASSERT_MSG(601, stack, STACK_STR);
            HSD_ASSERT(601, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            f1 = ((ByteCodeVal*) &stack->data)->f;
            ((ByteCodeVal*) &stack->data)->i = (f1 > f0);
            break;
        case 0x35:
            BC_ASSERT_MSG(606, stack, STACK_STR);
            HSD_ASSERT(606, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->f <= f0);
            break;
        case 0x36:
            BC_ASSERT_MSG(611, stack, STACK_STR);
            HSD_ASSERT(611, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            f1 = ((ByteCodeVal*) &stack->data)->f;
            ((ByteCodeVal*) &stack->data)->i = (f1 >= f0);
            break;
        case 0x37:
            BC_ASSERT_MSG(616, stack, STACK_STR);
            HSD_ASSERT(616, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            f1 = ((ByteCodeVal*) &stack->data)->f;
            ((ByteCodeVal*) &stack->data)->i = (f1 == f0);
            break;
        case 0x38:
            BC_ASSERT_MSG(621, stack, STACK_STR);
            HSD_ASSERT(621, stack->next);
            f0 = ((ByteCodeVal*) &stack->data)->f;
            stack = HSD_SListRemove(stack);
            f1 = ((ByteCodeVal*) &stack->data)->f;
            ((ByteCodeVal*) &stack->data)->i = (f1 != f0);
            break;
        case 0x29:
            BC_ASSERT_MSG(626, stack, STACK_STR);
            HSD_ASSERT(626, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i < d1);
            break;
        case 0x2A:
            BC_ASSERT_MSG(631, stack, STACK_STR);
            HSD_ASSERT(631, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i > d1);
            break;
        case 0x2B:
            BC_ASSERT_MSG(636, stack, STACK_STR);
            HSD_ASSERT(636, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i <= d1);
            break;
        case 0x2C:
            BC_ASSERT_MSG(641, stack, STACK_STR);
            HSD_ASSERT(641, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i >= d1);
            break;
        case 0x2D:
            BC_ASSERT_MSG(646, stack, STACK_STR);
            HSD_ASSERT(646, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i == d1);
            break;
        case 0x2E:
            BC_ASSERT_MSG(651, stack, STACK_STR);
            HSD_ASSERT(651, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            ((ByteCodeVal*) &stack->data)->i =
                (((ByteCodeVal*) &stack->data)->i != d1);
            break;
        case 0x2F:
            BC_ASSERT_MSG(656, stack, STACK_STR);
            HSD_ASSERT(656, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            {
                int val = 0;
                if (((ByteCodeVal*) &stack->data)->i != 0 && d1 != 0) {
                    val = 1;
                }
                ((ByteCodeVal*) &stack->data)->i = val;
            }
            break;
        case 0x30:
            BC_ASSERT_MSG(661, stack, STACK_STR);
            HSD_ASSERT(661, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            {
                int val = 0;
                if (((ByteCodeVal*) &stack->data)->i != 0 || d1 != 0) {
                    val = 1;
                }
                ((ByteCodeVal*) &stack->data)->i = val;
            }
            break;
        case 0x32:
            BC_ASSERT_MSG(666, stack, STACK_STR);
            HSD_ASSERT(666, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            d0 = ((ByteCodeVal*) &stack->data)->i;
            ((ByteCodeVal*) &stack->data)->i =
                (d0 == 0 && d1 != 0) || (d0 != 0 && d1 == 0);
            break;
        case 0x39:
            BC_ASSERT_MSG(671, stack, STACK_STR);
            HSD_ASSERT(671, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            stack->data = (void*) (((ByteCodeVal*) &stack->data)->i & d1);
            break;
        case 0x3A:
            BC_ASSERT_MSG(676, stack, STACK_STR);
            HSD_ASSERT(676, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            stack->data = (void*) (((ByteCodeVal*) &stack->data)->i | d1);
            break;
        case 0x3B:
            BC_ASSERT_MSG(681, stack, STACK_STR);
            HSD_ASSERT(681, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            stack->data = (void*) (((ByteCodeVal*) &stack->data)->i ^ d1);
            break;
        case 0x27:
            BC_ASSERT_MSG(687, stack, STACK_STR);
            HSD_ASSERT(687, stack->next);
            d1 = ((ByteCodeVal*) &stack->data)->i;
            stack = HSD_SListRemove(stack);
            d0 = ((ByteCodeVal*) &stack->data)->i;
            ((ByteCodeVal*) &stack->data)->i = (d0 + HSD_Randi((d1 - d0) + 1));
            break;
        default:
            OSReport("unexpected opcode 0x%x.\n\0\0\0", last_command);
            HSD_Panic("bytecode.c", 693, "");
            break;
        }
    }
}


f32 bytecode_cos(f32 x)
{
    if (x) {
        x += 1.5707963267948966;
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 1.0f;
}


f32 bytecode_sin(f32 x)
{
    if (x) {
        if (x < 0.0f) {
            return -sinPos(-x);
        }
        return sinPos(x);
    }
    return 0.0f;
}

