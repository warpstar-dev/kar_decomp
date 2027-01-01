#include "types.h"
#include "dolphin/mtxtypes.h"
#include "game/vcwork.h"
#include "game/mpcoll.h"
#include "game/machine.h"

void vcUpdateAirflow(VcWork* p) {
    Vec3 v;
    f32 s = mpComputeAirflowVector(p->gobj, p->env_sphere, &v);
    p->airflow_vel.x = v.x * s;
    p->airflow_vel.y = v.y * s;
    p->airflow_vel.z = v.z * s;
}
