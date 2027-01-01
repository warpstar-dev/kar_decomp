#ifndef GAME_LBHVQM_H
#define GAME_LBHVQM_H

/* lbhvqm.c: HVQM movie playback. */

#include "types.h"
#include "dolphin/mtxtypes.h"

#ifdef __cplusplus
extern "C" {
#endif

struct HVQM4PlayerEx;

/* A movie opened by lbhvqm_OpenMovie (0x28 bytes from the HSD heap; lbhvqm.c asserts "movie->picture_buff"). The
 * lbhvqm_* / HVQM4PlayerEx wrappers take it and pass `player` on. */
typedef struct LbMovie {
    /* 0x00 */ const char* path;     /* lbhvqm_OpenMovie's path, passed to the player open (HVQM4PlayerExOpen(const char* path, ..)) */
    /* 0x04 */ struct HVQM4PlayerEx* player; /* the HVQM4 player handle HVQM4PlayerExOpen returns */
    /* 0x08 */ u8* picture_buff;   /* the decoded frame: width * height + 2 quarter planes, 0x40 aligned */
    /* 0x0C */ s32 xC;
    /* 0x10 */ u32 width;          /* HVQM4PlayerExGetWidth(player) */
    /* 0x14 */ u32 height;         /* HVQM4PlayerExGetHeight(player) */
    /* 0x18 */ s32 picture_ready;  /* 0 after the alloc; the decode thread lbhvqm_DispThread sets it per frame */
    /* 0x1C */ s32 sound;          /* lbhvqm_OpenMovie's sound: nonzero stops BGM/FGM and sets up the audio buffers */
    /* 0x20 */ void (*on_pause)(struct LbMovie* movie);  /* lbhvqm_OpenMovie's on_pause (every caller passes lbhvqm_PauseMovie):
                                         * lbhvqm_PauseAllMovies calls every open movie's on the disk-error path
                                         * (lbDvdDiskErrorThink / lbDvdHandleDiskError, after pausing the streams and voices) */
    /* 0x24 */ void (*on_resume)(struct LbMovie* movie); /* lbhvqm_OpenMovie's on_resume (lbhvqm_ResumeMovie): lbhvqm_CheckDiskError calls them once fn_lbDvd_HasDiskError says so;
                                         * both are called with the movie (lbhvqm_PauseMovie / ResumeMovie read its sound flag) */
} LbMovie; /* size 0x28 */

/* The open movies (lbhvqm_movieList): lbhvqm_OpenMovie links a 0xC node ("new") at the head,
 * lbhvqm_CloseMovie unlinks and frees it. */
typedef struct LbMovieNode {
    LbMovie* movie;
    struct LbMovieNode* next;
    struct LbMovieNode* prev;
} LbMovieNode;

LbMovie* lbhvqm_OpenMovie(const char* path, s32 sound, s32 loop, s32 buf_count, void (*on_pause)(LbMovie* movie),
                          void (*on_resume)(LbMovie* movie));
void lbhvqm_PauseMovie(LbMovie* movie);
void lbhvqm_ResumeMovie(LbMovie* movie);
/* the disk-error callers pass the drive state; the body does not read it */
void lbhvqm_PauseAllMovies(s32 disk_error);

void lbhvqm_InitMovieSystem(void); /* 0x80077980 */

void lbErrorText_Create(s32 idx);
void lbErrorText_Set(s32 unused, s32 idx);
/* the disk-error callers pass the error index (lbDvdDiskError.cur, 11 for the network one); neither body reads it */
void lbErrorText_Draw(s32 idx);
void lbErrorText_Destroy(s32 idx);
void lbhvqm_SetupPictureTev(void);
void* lbhvqm_DispThread(void* arg);

BOOL lbNetCheckError(void);

s32 lbhvqm_GetMovieWidth(LbMovie* p);
s32 lbhvqm_GetMovieHeight(LbMovie* p);
s32 lbhvqm_StartMovie(LbMovie* p);

void lbErrorText_Init(void);
s32 lbNetErrorThink(void);
void lbNetShutdown(void);
void lbNetInitError(void);

struct LbMovie;
void lbhvqm_ExitMovieSystem(void);
void lbhvqm_PausePlayer(struct LbMovie* p);
s32 lbhvqm_IsMovieRunning(LbMovie* p);
s32 lbhvqm_CloseMovie(LbMovie* obj);
s32 lbhvqm_ExitMovie(LbMovie* movie);
void lbhvqm_ResumePlayer(struct LbMovie* p);
s32 lbhvqm_Shutdown(void);
void lbhvqm_GetPicture(LbMovie* p, u8** a, s32* b, s32* c);
void lbhvqm_DrawPicture(u8* image, u32 w, u32 h, u8 alpha, Mtx* mtx, f32 x0, f32 y0, f32 x1, f32 y1);

/* lbhvqm.c's audio stream state (its writer); the movie teardown clears it too */
struct _AXVPB;
extern struct _AXVPB* lbhvqm_voice[2];
/* an ARQCallback: lbhvqm_StreamAudioBlock posts it with the second audio buffer's ARAM request; starts both voices */
void lbhvqm_RunMovieVoices(u32 request);

/* the movies the game modes play: the title's demo movie and the opening */

s32 lbhvqm_CheckDiskError(void);
#ifdef __cplusplus
}
#endif

#endif
