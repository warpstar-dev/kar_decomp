#include "types.h"
#include "game/a2d_courseperform.h"
#include "dolphin/os/OSError.h"

/* CoursePerform's default object and its text dumper. The helpers are plain statics: their literals are pooled at their
 * definition (before the dumper's own), they are inlined and the linker strips their copies. */

CoursePerform courseDesc = {
    {1234.0f, 1234.0f, 1234.0f, 1234.0f, 1234.0f, 1234.0f, 1234.0f},
    25.0f,
    1.0f,
    0.03f,
    {
        {"\221\220\222n", "GROUND_GRASS*", {1.2f, 1.0f}, {0.5f, 0.5f}, {0.0f, 0.0f}}, /* 草地 */
        {"\203\211\203t", "GROUND_SAND*", {1.0f, 1.0f}, {0.5f, 0.5f}, {0.0f, 0.0f}}, /* ラフ */
        {"\223y", "GROUND_CLAY*", {1.2f, 1.0f}, {0.5f, 0.5f}, {0.0f, 0.0f}}, /* 土 */
        {"\213\363\221\220", "GROUND_MEADOW*", {1.0f, 1.0f}, {0.5f, 0.5f}, {0.0f, 0.0f}}, /* 空草 */
        {"\212\212\202\350\214n", "GROUND_ICE*", {1.0f, 1.0f}, {0.5f, 0.5f}, {0.0f, 0.0f}}, /* 滑り系 */
        {"\227\254\202\352\214n", "GROUND_BELT*", {1.0f, 1.0f}, {0.5f, 0.5f}, {0.0f, 0.0f}}, /* 流れ系 */
        {"\213\264", "GROUND_BRIDGE*", {1.0f, 1.0f}, {0.1f, 0.3f}, {0.01f, 0.01f}}, /* 橋 */
        {"\227n\212\342", "GROUND_YOGANDAN*", {1.0f, 1.0f}, {0.1f, 0.3f}, {0.0f, 0.0f}}, /* 溶岩 */
        {"\220\354", "GROUND_NAGARE*", {1.0f, 5.0f}, {0.1f, 0.3f}, {0.0f, 0.0f}}, /* 川 */
        {"\212C", "GROUND_SEA*", {1.0f, 5.0f}, {0.1f, 0.3f}, {0.0f, 0.0f}}, /* 海 */
        {"Big\203M\203A", "GROUND_BIGGEAR*", {1.0f, 1.0f}, {0.5f, 0.5f}, {0.0f, 0.0f}}, /* Bigギア */
        {"\225\201\222\312", "GROUND*", {1.0f, 1.0f}, {0.5f, 0.5f}, {0.0f, 0.0f}}, /* 普通 */
    },
};

static void cpIndent(u32 n)
{
    u32 i;
    for (i = 0; i < n; i++) {
        OSReport("    ");
    }
}

static void cpComment(u32 n, char* s)
{
    cpIndent(n);
    OSReport("/// %s\n", s);
}

static void cpString(u32 n, char* name, char* s)
{
    cpComment(n, name);
    cpIndent(n);
    OSReport("\"%s\",\n", s);
}

static void cpFloat(u32 n, char* name, f32 v)
{
    cpComment(n, name);
    cpIndent(n);
    OSReport("%ff,\n", v);
}

static void cpFloatArray(u32 n, char* name, f32* v, u32 count)
{
    u32 i;
    cpComment(n, name);
    cpIndent(n);
    OSReport("{ ");
    for (i = 0; i < count; i++) {
        OSReport("%ff, ", v[i]);
    }
    OSReport("},\n");
}

static void cpVec2(u32 n, char* name, f32* v)
{
    cpComment(n, name);
    cpIndent(n);
    OSReport("{ %ff, %ff },\n", v[0], v[1]);
}

static void cpGround(u32 n, GroundPerform* g)
{
    cpIndent(n);
    OSReport("{\n");
    cpString(n + 1, "地面名", g->name);
    cpString(n + 1, "\203}\203e\203\212\203A\203\213\226\274", g->material);
    cpVec2(n + 1, "\226\200\216C\214W\220\224", g->friction);
    cpVec2(n + 1, "\203o\203\223\203v\216\374\212\372[m]", g->bumpPeriod);
    cpVec2(n + 1, "\203o\203\223\203v\215\202\202\263[m]", g->bumpHeight);
    cpIndent(n);
    OSReport("},\n");
}

CoursePerform* CoursePerform_GetDesc(void)
{
    return &courseDesc;
}

void CoursePerform_Print(CoursePerform* p)
{
    u32 i;
    OSReport("/// \203R\201[\203X\220\253\224\134\n");
    OSReport("static CoursePerform   courseDesc = {\n");
    cpFloatArray(1, "乱数種", p->randomSeed, 7);
    cpFloat(1, "\217d\227\315\211\301\221\254\223x[m/s/s]", p->gravity);
    cpFloat(1, "\225\307\222e\220\253\214W\220\224", p->wallBounce);
    cpFloat(1, "\225\307\226\200\216C\214W\220\224", p->wallFriction);
    cpIndent(1);
    OSReport("/// \222n\226\312\220\253\224\134\n");
    cpIndent(1);
    OSReport("{\n");
    for (i = 0; i < 12; i++) {
        cpGround(2, &p->ground[i]);
    }
    cpIndent(1);
    OSReport("},\n");
    OSReport("};\n");
}
