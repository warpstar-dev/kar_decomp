#include "types.h"
#include "game/a2d_raceinfo.h"
#include "game/a2d_gamesession.h"
#include "game/a2d_gameobj.h"
#include "game/a2d_gamemode.h"
#include "game/heap.h"
#include "game/kar_cpp.h"
#include "game/a2d_sound.h"
#include "msl/string.h"
#include "game/a2d_kirby.h"
#include "game/a2d_base.h"
#include "game/kar_vector.h"

GameModeMgr::GameModeMgr(RaceInfo* info) : memento(info), game(&memento, this, 1)
{
    done = 0;
    result = 0;
    xB2C = 0;
    finishTime = 0;
    newRecord = 0;
    game.logo.drawLoading = 1;
    if (memento.info->setting.mode == 4) {
        operate = new (operateBuf) GameModeTuning(&game);
    } else if (memento.info->setting.mode == 3) {
        operate = new (operateBuf) GameModeDemo(&game);
    } else {
        operate = new (operateBuf) GameModeCameraMove(&game);
    }
}

GameModeHandle::~GameModeHandle() {}

GameModeMgr::~GameModeMgr()
{
    SoundPlayer_StopAll(&game.soundPlayer);
    SoundHandle_Stop(&game.ambientSound);
    operate->~GameModeOperate();
}

static inline void clr(KeyRecord* e)
{
    e->pos = e->keys.data;
    e->keys.size = 0;
}

/* the game object and the GameModeCameraMove are rebuilt */
void GameModeMgr::Restart()
{
    GameModeOperate::Component::Memento* x;
    SoundPlayer_StopAll(&game.soundPlayer);
    SoundHandle_Stop(&game.ambientSound);
    clr(&game.arg->keys[0]);
    clr(&game.arg->keys[1]);
    clr(&game.arg->keys[2]);
    clr(&game.arg->keys[3]);
    x = game.arg;
    game.~GameModeOperate_Component();
    {
        HeapFillGuard fill;
        memset(&game, 0xA18, 0);
        new (&game) GameModeOperate_Component(x, this, 1);
    }
    operate->~GameModeOperate();
    new (operateBuf) GameModeCameraMove(&game);
    xB2C = 0;
}

/* the running mode becomes a GameModeCountDown (for the replay, on a rebuilt game object) */
void GameModeMgr::StartCountDown(bool replay)
{
    if (replay) {
        GameModeOperate::Component::Memento* x = game.arg;
        operate->~GameModeOperate();
        game.~GameModeOperate_Component();
        new (&game) GameModeOperate_Component(x, this, 0);
    } else {
        operate->~GameModeOperate();
    }
    new (operateBuf) GameModeCountDown(&game, replay);
}

/* the running mode becomes a GameModeRace */
void GameModeMgr::StartRace(bool replay)
{
    operate->~GameModeOperate();
    new (operateBuf) GameModeRace(&game, replay);
}

/* set done (Race2D_Step then deletes the manager and, with an info, returns result; without one it goes back to the select mode) and the result */
void GameModeMgr::Finish(s32 result)
{
    done = 1;
    this->result = result;
}

s32 GameModeMgr::GetResultRank(s32 player)
{
    return resultRank[player];
}

void GameModeMgr::SetResultRank(s32 player, s32 rank)
{
    resultRank[player] = rank;
}

s32 GameModeMgr::GetFinishTime()
{
    return finishTime;
}

u8 GameModeMgr::IsNewRecord()
{
    return newRecord;
}

void GameModeMgr::SetFinishTime(s32 time)
{
    KirbyHandle* v;
    GameSession* m;
    finishTime = time;
    v = dynamic_cast<KirbyHandle*>(ObjCollect<KirbyHandle>::head);
    m = game.session.get();
    newRecord = GameSession_CheckNewRecord(m, v->GetPlayer());
}
