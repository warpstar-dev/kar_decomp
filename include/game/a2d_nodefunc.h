#ifndef _GAME_A2D_NODEFUNC_H_
#define _GAME_A2D_NODEFUNC_H_

/* The node function the collision trees are walked with, as a member pointer. The pointer's record stands where this is parsed: in
 * front of the effect lists' (game/a2d_effectlists.h) in some files, behind them in the others. */

#include "game/colldobjdesc.h"

typedef void (CollJObj::Node::*NodeFunc)();
inline NodeFunc CopyWorldMtxFunc() { return &CollJObj::Node::fn_CopyWorldMtx; }

#endif
