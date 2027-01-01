#ifndef _GAME_A2D_ROUTEEM_H_
#define _GAME_A2D_ROUTEEM_H_

/*
 * RouteEM, out of game/a2d_base.h (its sector search tree needs msl/vector_t.h). The course bounds at 0x30 are
 * Route's own (Route::bounds, game/collbox.h's Box); C units see the flat C view.
 */

#include "game/a2d_base.h"
#include "game/kar_vec.h"
#include "msl/vector_t.h"

/* RouteEM : Singleton<Route>, Route (vtable 804E077C; 0x50; __ct__7RouteEMFP7FL_JObj, __dt__7RouteEMFv): the course's
   Route; its users reach it as __dynamic_cast<RouteEM>(__dynamic_cast<Route>(Singleton<Route> instance)) */
/* the sector search tree node (0x2C), Route::root: RouteEM_BuildTree allocates it, RouteEM_BuildNode splits a node along
 * x (type 1) or z (type 2) at `split` and keeps the sectors that straddle it in `items` with their x/z bounds,
 * RouteEM_FindSector walks it, RouteEM_DestroyNode frees a subtree, ~Node
 * frees items. */
struct Route::Node {
    u8 type;                /* 0x00 */
    f32 split;              /* 0x04 */
    Vec min;              /* 0x08 */
    Vec max;              /* 0x14 */
    Node* left;             /* 0x20 */
    Node* right;            /* 0x24 */
    Vector<u16>* items;     /* 0x28 */
    Node() : left(0), right(0), items(0) {}
    ~Node() { if (items) delete items; }
    Node* GetRight() { return right; }
    Node* GetLeft() { return left; }
};
typedef struct RouteEM : Route {
    /* RouteEM_BuildNode's build context (0x14): the node being split, the parent context, the node's sector indices and the
     * sorted x / z split candidates (NULL: taken from the nearest parent that has them); RouteEM_BuildTree builds the root
     * one, ~Ctx frees its three vectors */
    struct Ctx {
        Node* node;             /* 0x00 */
        Ctx* parent;            /* 0x04 */
        Vector<u16>* items;     /* 0x08 */
        Vector<f32>* xs;        /* 0x0C */
        Vector<f32>* zs;        /* 0x10 */
        Ctx() : node(0), parent(0), items(0), xs(0), zs(0) {}
        ~Ctx()
        {
            if (items) delete items;
            if (xs) delete xs;
            if (zs) delete zs;
        }
    };
    RouteEM(struct FL_JObj* model);
    virtual ~RouteEM() {}
    virtual struct Sector* NewSector(const struct Vec& a, const struct Vec& b, f32 start, f32 length) { return new SectorEM(a, b, start, length); }
} RouteEM;                  /* 0x50 */
extern "C" void RouteEM_Build(Route* self);
extern "C" void RouteEM_BuildTree(Route* self);
extern "C" void RouteEM_DestroyNode(Route* self, Route::Node* n);
extern "C" void RouteEM_DestroyTree(Route* self);

inline Route::~Route()      /* the search tree, every sector, then the vector's storage */
{
    RouteEM_DestroyTree(this);
    for (u32 i = 0; i < sectors.size; i++) {
        delete sectors.data[i];
    }
}

#endif
