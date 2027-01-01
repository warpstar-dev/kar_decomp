/* The CourseFactory file: the per-course camera block (infoDesc, its dumper prints "static CourseFactoryInfo infoDesc[] = {"),
 * its getters and dumper, the course background table and its accessors, the ctors of CourseFactory and its Memento, and
 * RouteEM's and SectorEM's inline members, kept here because this file is the first to use them. The class tables behind
 * CourseBgDescTable come out in the order Memento, Sector, Singleton<Route>, RouteEM, SectorEM, Course::ControlPolicy,
 * CourseFactory, Singleton<CourseFactory>: that order needs CourseFactory's three pointers with their own classes. */
#include "types.h"
#include "game/sfxid.h"
#include "game/a2d_courseperform.h"
#include "sysdolphin/baselib/random.h"
#include "game/a2d_base.h"
#include "game/a2d_raceinfo.h"
#include "msl/string.h"
#include "dolphin/os/OSError.h"
#include "game/a2d_effector.h"
#include "game/a2d_sector.h"
#include "game/a2d_routeem.h"
#include "game/a2d_stardust.h"
#include "game/a2d_nodefunc.h"
#include "game/a2d_effectlists.h"
#include "game/a2d_coursepolicy.h"
#include "game/a2d_bg0000.h"
#include "game/a2d_bg1000.h"
#include "game/a2d_bg3000.h"
#include "game/a2d_bg4000.h"
#include "game/a2d_bg5000.h"
#include "game/a2d_bg8000.h"
#include "game/a2d_bga000.h"
#include "game/a2d_maplists.h"
#include "game/a2d_stardustloops.h"
#include "game/a2d_itemlists.h"
#include "game/a2d_rumbleinfo.h"
#include "game/a2d_sheettexmgr.h"
#include "game/singleton.h"
#include "game/heap.h"
#include "game/kar_cpp.h"
#include "game/fl_dvd.h"

/* the classes whose records every actor file has at the head of its .data, in the order of the inline casts */
inline RumbleInfo* GetRumbleInfo() { return dynamic_cast<RumbleInfo*>(Singleton<RumbleInfo>::instance); }
#include "game/a2d_menufolder.h"
#include "game/a2d_kirbylists.h"
extern "C" {
static CourseFactoryInfo infoDesc[7] = {
    { { -20.5f, 9.0f, -6.0f, 23.0f, -7.0f, 14.0f }, 0.5f, -14.0f },
    { { -32.0f, 18.0f, -11.0f, 34.0f, 7.0f, 15.0f }, 4.0f, -18.0f },
    { { -32.0f, 14.0f, -21.0f, 31.0f, 1.0f, 30.0f }, 0.5f, -18.0f },
    { { -24.0f, 14.0f, -14.0f, 24.0f, 13.0f, 31.0f }, 0.5f, 0.0f },
    { { -40.0f, 10.0f, -37.0f, 30.0f, -4.0f, 37.0f }, 8.0f, -19.0f },
    { { -30.0f, 1.0f, -27.0f, 32.0f, 13.0f, 26.0f }, 3.0f, -16.0f },
    { { -26.0f, -4.0f, -21.0f, 24.0f, 12.0f, 25.0f }, 0.5f, -15.0f },
};
}

/* the current course's row of infoDesc (RaceInfo::course of the factory's Memento) */
extern "C" CourseFactoryInfo* CourseFactory_GetCurrentInfo(void)
{
    CourseFactory* o = dynamic_cast<CourseFactory*>(Singleton<CourseFactory>::instance);
    return &infoDesc[o->arg->info->setting.course];
}

extern "C" CourseFactoryInfo* CourseFactory_GetInfo(s32 i)
{
    return &infoDesc[i];
}

extern "C" void CourseFactory_DumpInfo(void)
{
    CourseFactoryInfo* row;
    u32 i;
    u32 j;
    OSReport("/// コースファクトリ情報\n");
    OSReport("static CourseFactoryInfo infoDesc[] = {\n");
    for (i = 0, row = infoDesc; i < 7; i++, row++) {
        OSReport("    { ");
        OSReport("{ ");
        for (j = 0; j < 6; j++) {
            OSReport("%ff, ", row->fixedCameraPos[j]);
        }
        OSReport("}, ");
        OSReport("%ff, ", row->humanExtraDist);
        OSReport("%ff, ", row->claccoZLimit);
        OSReport("},\n");
    }
    OSReport("};\n");
}

extern "C" {
char* var_CourseLabels[8] = {
    "The \221\220\201I (000E)",
    "The \215\273\201I (1014)",
    "The \213\363\201I (3012)",
    "The \211\212\201I (400F)",
    "The \214\365\201I (8015)",
    "The \220\205\201I (500F)",
    "The \223S\201I (A009)",
    "The \213t\213\363\201I (3200)",
};
CourseBgDesc CourseBgDescTable[8] = {
    { "The \221\220\201I (000F)", "A2a2dBG_000F.dat", "A2EfBg00.dat", 10000, 12, 13, SFX_a2d_map_amb_kusa, SFX_a2d_eff_kusa, 7 },
    { "The \215\273\201I (1015)", "A2a2dBG_1015.dat", "A2EfBg01.dat", 10155, 3, 4, SFX_a2d_map_amb_desert, SFX_a2d_eff_suna, 7 },
    { "The \213\363\201I (3013)", "A2a2dBG_3013.dat", "A2EfBg03.dat", 10300, 14, 15, SFX_a2d_map_amb_sky, SFX_a2d_eff_etc, 6 },
    { "The \211\212\201I (400F)", "A2a2dBG_400F.dat", "A2EfBg04.dat", 10443, 5, 6, SFX_a2d_map_amb_kazan, SFX_a2d_eff_etc, 6 },
    { "The \214\365\201I (8015)", "A2a2dBG_8015.dat", "A2EfBg08.dat", 10800, 8, 9, SFX_a2d_map_amb_light, SFX_a2d_eff_etc, 6 },
    { "The \220\205\201I (5010)", "A2a2dBG_5010.dat", "A2EfBg05.dat", 10500, 16, 17, SFX_a2d_map_amb_water, SFX_a2d_eff_etc, 5 },
    { "The \223S\201I (A00B)", "A2a2dBG_A00B.dat", "A2EfBg0A.dat", 11000, 10, 11, SFX_a2d_map_amb_iron, SFX_a2d_eff_etc, 5 },
    /* the eighth course ("The 逆空！", var_CourseLabels[7]) has a row of zeros */
};

}

extern "C" char* CourseBgDesc_GetBgFile(s32 i)
{
    return CourseBgDescTable[i].bg_file;
}

extern "C" char* CourseBgDesc_GetEfFile(s32 i)
{
    return CourseBgDescTable[i].ef_file;
}

extern "C" s32 CourseBgDesc_GetLapNum(s32 i)
{
    return CourseBgDescTable[i].lapNum;
}

extern "C" s32 CourseBgDesc_GetNum(void)
{
    return 0x7;
}

extern "C" char* CourseBgDesc_GetName(s32 i)
{
    return CourseBgDescTable[i].name;
}

extern "C" char* CourseBgDesc_GetEffectFile(s32 i)
{
    return CourseBgDescTable[i].ef_file;
}

inline CourseFactory::~CourseFactory() {}

CourseFactory::CourseFactory(Memento* arg) : arg(arg)
{
    u32 seed;
    u32* saved;
    u32 local;
    char* name;

    if (arg->info->setting.mode == 1 || arg->info->setting.mode == 2) {
        yakumono = 1;
    } else {
        yakumono = arg->info->setting.yakumono;
    }
    if (arg->info->setting.mode == 0 || arg->info->setting.mode == 4) {
        seed = HSD_Randi(0xFFFF);
    } else {
        seed = CoursePerform_GetDesc()->randomSeed[arg->info->setting.course];
    }
    {
        course = kar::auto_ptr<Course>(new Course(CourseBgDesc_GetName(arg->info->setting.course), seed, arg->scenes[0], arg->scenes[1], yakumono, arg->info->setting.mode == 2));
    }
    route = kar::auto_ptr<RouteEM>(new RouteEM(course.get()->model.get()));
    RouteEM_Build(route.get());
    saved = HSD_RandSeedPtr;
    local = seed;
    HSD_RandSeedPtr = &local;
    name = CourseBgDescTable[arg->info->setting.course].name;
    if (strcmp(name, "The \221\220\201I (000F)") == 0) policy = kar::auto_ptr<Course::ControlPolicy>(new BG0000);
    else if (strcmp(name, "The \215\273\201I (1015)") == 0) policy = kar::auto_ptr<Course::ControlPolicy>(new BG1000);
    else if (strcmp(name, "The \213\363\201I (3013)") == 0) policy = kar::auto_ptr<Course::ControlPolicy>(new BG3000);
    else if (strcmp(name, "The \211\212\201I (400F)") == 0) policy = kar::auto_ptr<Course::ControlPolicy>(new BG4000);
    else if (strcmp(name, "The \220\205\201I (5010)") == 0) policy = kar::auto_ptr<Course::ControlPolicy>(new BG5000);
    else if (strcmp(name, "The \214\365\201I (8015)") == 0) policy = kar::auto_ptr<Course::ControlPolicy>(new BG8000);
    else if (strcmp(name, "The \223S\201I (A00B)") == 0) policy = kar::auto_ptr<Course::ControlPolicy>(new BGA000);
    course.get()->policy = policy.get();
    HSD_RandSeedPtr = saved;
}

inline RouteEM::RouteEM(struct FL_JObj* model) : Route(model) {}

extern "C" CourseBgDesc CourseBgDescTable[];

s32 CourseFactory_GetBgm(CourseFactory* p) {
    return CourseBgDescTable[p->arg->info->setting.course].bgm;
}

s32 CourseFactory_GetBgmAlt(CourseFactory* p) {
    return CourseBgDescTable[p->arg->info->setting.course].bgmAlt;
}

s32 CourseFactory_GetAmbientSound(CourseFactory* p) {
    return CourseBgDescTable[p->arg->info->setting.course].ambientSound;
}

s32 CourseFactory_GetLapNum(CourseFactory* p) {
    return CourseBgDescTable[p->arg->info->setting.course].lapNum;
}

s32 CourseFactory_GetGroundSpray(CourseFactory* p) {
    return CourseBgDescTable[p->arg->info->setting.course].groundSpray;
}

s32 CourseFactory_GetGroundSound(CourseFactory* p) {
    return CourseBgDescTable[p->arg->info->setting.course].groundSound;
}

#include "game/fl_scene.h"

CourseFactory::Memento::Memento(RaceInfo* u) : info(u), archive(0)
{
    DVDData* r;
    r = new DVDData(CourseBgDescTable[u->setting.course].bg_file, 0);
    archive = kar::auto_ptr<DVDData>(r);
    r = archive.get();
    while (!r->loaded) {
    }
    scenes[0] = FL_LoadScene(FL_ArchiveGetData(r->data, 0));
    r = archive.get();
    while (!r->loaded) {
    }
    scenes[1] = FL_LoadScene(FL_ArchiveGetData(r->data, 1));
}
