#include "types.h"
#include "game/a2d_effect.h"
#include "game/a2d_gameeffect.h"

extern "C" {
/* the image sections of GameEffect_LoadAssets by number */
typedef struct GameEffectImageName {
    s32 id;
    char* name;
} GameEffectImageName;
GameEffectImageName var_gameEffectImageNames[7] = {
    { 0, "com00_image_desc" },
    { 1, "com01_image_desc" },
    { 2, "com02_image_desc" },
    { 3, "com03_image_desc" },
    { 4, "com04_image_desc" },
    { 5, "com05_image_desc" },
    { 6, "com06_image_desc" },
};

char* GameEffect_GetImageName(u32 i)
{
    if (i < 7) {
        return var_gameEffectImageNames[i].name;
    }
    return 0;
}
}

/* image section 0 of GameEffect_LoadAssets (GameEffect_GetImageName(0) names it) */
extern "C" {
HSD_ImageDesc* GameEffect_GetMaskImage(void)
{
    GameEffect* p = dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance);
    return p->images[0];
}
}

/* image section 1 of GameEffect_LoadAssets (GameEffect_GetImageName(1) names it) */
extern "C" {
HSD_ImageDesc* GameEffect_GetIndImage(void)
{
    GameEffect* p = dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance);
    return p->images[1];
}
}

/* image section 2 of GameEffect_LoadAssets (GameEffect_GetImageName(2) names it) */
extern "C" {
HSD_ImageDesc* GameEffect_GetLoupeIndImage(void)
{
    GameEffect* p = dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance);
    return p->images[2];
}
}

/* image section 4 of GameEffect_LoadAssets (GameEffect_GetImageName(4) names it) */
extern "C" {
HSD_ImageDesc* GameEffect_GetRearHideIndImage(void)
{
    GameEffect* p = dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance);
    return p->images[4];
}
}

/* image section 3 of GameEffect_LoadAssets (GameEffect_GetImageName(3) names it) */
extern "C" {
HSD_ImageDesc* GameEffect_GetRearHideMaskImage(void)
{
    GameEffect* p = dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance);
    return p->images[3];
}
}

/* image section 5 of GameEffect_LoadAssets (GameEffect_GetImageName(5) names it) */
extern "C" {
HSD_ImageDesc* GameEffect_GetVoiceIndImage(void)
{
    GameEffect* p = dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance);
    return p->images[5];
}
}

/* image section 6 of GameEffect_LoadAssets (GameEffect_GetImageName(6) names it) */
extern "C" {
HSD_ImageDesc* GameEffect_GetSlideBlurImage(void)
{
    GameEffect* p = dynamic_cast<GameEffect*>(Singleton<GameEffect>::instance);
    return p->images[6];
}
}
