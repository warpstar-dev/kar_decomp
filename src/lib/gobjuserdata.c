/* HSD GObj user data (sysdolphin baselib gobjuserdata.c), ported from the Melee decomp. */
#include <sysdolphin/baselib/gobj.h>
#include <sysdolphin/baselib/debug.h>

void GObj_InitUserData(HSD_GObj* gobj, u8 kind, void (*remove_func)(void* user_data),
                         void* data)
{
    HSD_ASSERT(40, gobj->user_data_kind == HSD_GOBJ_USER_DATA_NONE);
    gobj->user_data_kind = kind;
    gobj->user_data = data;
    gobj->user_data_remove_func = remove_func;
}

void* HSD_GObjUserDataUnlink(HSD_GObj* gobj)
{
    void* data;
    if (gobj->user_data_kind != HSD_GOBJ_USER_DATA_NONE) {
        gobj->user_data_kind = HSD_GOBJ_USER_DATA_NONE;
        data = gobj->user_data;
        gobj->user_data = NULL;
        gobj->user_data_remove_func = NULL;
    } else {
        data = NULL;
    }
    return data;
}

void GObj_RemoveUserData(HSD_GObj* gobj)
{
    if (gobj->user_data_kind == HSD_GOBJ_USER_DATA_NONE) {
        return;
    }

    HSD_ASSERT(99, gobj->user_data_remove_func);
    gobj->user_data_remove_func(gobj->user_data);
    gobj->user_data_kind = HSD_GOBJ_USER_DATA_NONE;
    gobj->user_data = NULL;
}
