#ifndef GAME_HVQM4PLAYERDX_H
#define GAME_HVQM4PLAYERDX_H

/* HVQM4PlayerDx.c (the DOL's assert file name; src/lib/HVQM4PlayerDx.c and its neighbours): the HVQM4 movie player.
 * The open asserts name the handle "(hp = (hHVQM4PlayerEx)HVQM4Alloc(OSRoundUp32B(sizeof(HVQM4PlayerEx)))) != NULL"
 * (0x440 bytes) and its members hp->workbuff, hp->hBufv, hp->buff[i].bufv, hp->playerThreadStack and hp->read_buff.
 * The layout is HVQM4PlayerDx.c's (its local PlayerC view); members no assert names keep their offsets. */

#include "types.h"
#include "dolphin/os.h"
#include "dolphin/dvd.h"
#include "game/hvqm4dec.h"

#ifdef __cplusplus
extern "C" {
#endif

/* A frame buffer of the player's pools (hp->hBufv; HVQM4BufvGetFree hands one out): the decoded picture (video)
 * or samples (audio) at data. */
typedef struct HVQM4Bufv {
    struct HVQM4Bufv* next; /* the pool's ring of free buffers (HVQM4BufvCreate links it, HVQM4BufvGetFree unlinks) */
    struct HVQM4Bufv* prev;
    struct HVQM4Bufv* queueNext; /* the decoded-frame queue (AList_8045D9B4 head..tail: HVQM4BufvSetDisp appends,
                                  * HVQM4BufvGetDisp takes the oldest) */
    s32 size;   /* DCFlushRangeNoSync(data, size) before it is shown */
    void* data;
    s32 inUse;  /* 1 from the flush until the consumer drops it (fn_HVQM4PlayerExGetPicture / HVQM4PlayerExControlNormal clear it);
                 * HVQM4BufvGetFree only hands out frames with inUse 0 */
} HVQM4Bufv;

/* One of the player's three picture slots (hp->buff[3]; the asserts "hp->buff[0].bufv = HVQM4BufvGetFree(..)"). */
typedef struct HVQM4Buff {
    s32 valid;  /* holds a decoded picture: P pictures need slot0's, B pictures slot0's and slot2's (decode) */
    s32 state;  /* 1 when decoded and not yet shown */
    void* data; /* bufv->data: the decode target, and the reference picture of later P / B pictures */
    HVQM4Bufv* bufv;
} HVQM4Buff;

/* The file header's audio description (HVQM4AudioInfo in kar_wj HVQM4PlayerDx.h): HVQM4DecSoundCreate copies it
 * and keeps format; HVQM4DecSoundMaxDecodeSize doubles for channels == 1. */
typedef struct HVQM4AudioInfo {
    u8 channels;
    u8 x1;
    u8 format;
    u8 var_track_num;
    u32 samples_per_sec; /* initAudio: no audio when this and channels are 0 */
} HVQM4AudioInfo;

/* The audio decoder's handle (kar_wj HVQM4PlayerDx.h HVQM4DecSound; HVQM4DecSoundCreate allocates 0x24 bytes,
 * copies the HVQM4AudioInfo and keeps its format at 0x20). */
typedef struct HVQM4DecSound {
    HVQM4AudioInfo info;
    s32 state[6]; /* per channel: the predictor, then the step index (IMA ADPCM) */
    u32 format;
} HVQM4DecSound;

/* The video frame pool (hp->hBufv): HVQM4BufvCreate makes it with every frame on the free ring (HVQM4BufvGetFree takes
 * one, HVQM4BufvSetFree puts one back); HVQM4BufvSetDisp / HVQM4BufvGetDisp queue and dequeue the decoded frames through
 * queueNext. */
typedef struct AList_8045D9B4 {
    HVQM4Bufv* free;
    HVQM4Bufv* head;
    HVQM4Bufv* tail;
    s32 count;  /* frames queued (HVQM4BufvGetCount) */
    u8 pad10[0x20 - 0x10];
    HVQM4Bufv frames[1]; /* HVQM4BufvCreate's count frames; their pictures follow */
} AList_8045D9B4;

/* The audio frame pool (hp->audioPool): HVQM4BufaCreate makes the header and count frames, all on the free list; the
 * player takes a free frame (HVQM4BufaGetFree), queues it filled (HVQM4BufaSetDisp), and the audio side takes the queued frames
 * (HVQM4BufaGetDisp) and returns them to the free list (HVQM4BufaSetFree). */
typedef struct AudioBuf_8045DAE4 {
    struct AudioBuf_8045DAE4* freeNext;
    struct AudioBuf_8045DAE4* next; /* the filled queue */
    s32 size;   /* decoded bytes (the player stores samples * 4) */
    void* data; /* HVQM4DecSoundDecode's output */
} AudioBuf_8045DAE4;
typedef struct AudioPool_8045DAE4 {
    AudioBuf_8045DAE4* freeHead;
    AudioBuf_8045DAE4* freeTail;
    AudioBuf_8045DAE4* head; /* the filled queue */
    AudioBuf_8045DAE4* tail;
    s32 count; /* frames queued */
    u8 pad14[0x20 - 0x14];
    AudioBuf_8045DAE4 frames[1]; /* HVQM4BufaCreate's count frames; their samples follow */
} AudioPool_8045DAE4;

/* The movie file reader (hp->file; 0x80, HVQM4Alloc): HVQM4StreamOpen opens it and keeps a 0x210000-byte ring (buf..bufEnd)
 * filled by 0x18000-byte DVDReadAsyncPrio chunks (HVQM4StreamReadCallback chains them); HVQM4StreamRead copies out of the ring at rd. */
typedef struct Stream_8045C970 {
    /* 0x00 */ DVDFileInfo fileInfo;
    /* 0x3C */ void* alloc; /* the ring's raw HVQM4Alloc block (buf is it rounded up to 64) */
    /* 0x40 */ u8* buf;
    /* 0x44 */ u8* rd; /* where HVQM4StreamRead copies from */
    /* 0x48 */ u8* bufEnd;
    /* 0x4C */ s32 status; /* the last DVDGetCommandBlockStatus seen; each change goes to cb */
    /* 0x50 */ u32 size; /* the file length */
    /* 0x54 */ volatile u32 pos; /* file offset of rd (HVQM4StreamTell; HVQM4StreamSeek seeks it) */
    /* 0x58 */ volatile u32 end; /* file offset the read in flight ends at */
    /* 0x5C */ u8* volatile addr; /* ring address of the read in flight */
    /* 0x60 */ volatile u32 off; /* file offset read so far */
    /* 0x64 */ volatile s32 state; /* 0 reading, 1 idle, 2 end of file, -1 error */
    /* 0x68 */ volatile s32 stop; /* set while HVQM4StreamSeek seeks: no new read is started */
    /* 0x6C */ void (*cb)(void*, void*, s32);
    /* 0x70 */ void* cbArg0;
    /* 0x74 */ void* cbArg1;
    /* 0x78 */ void (*idle)(void); /* HVQM4StreamSetIdleCallback: called while HVQM4StreamRead waits for data */
    /* 0x7C */ u8 pad7C[4];
} Stream_8045C970;

/* The 0x14-byte GOP header in front of each GOP's records (HVQM4PlayerThread reads it, HVQM4PlayerDecodeGop decodes
 * video_frames + audio_frames records from it). */
typedef struct FrameHdrB {
    s32 prev;   /* back to the previous GOP header (stepping backwards) */
    s32 size;   /* the GOP's records after this header */
    u32 video_frames;
    u32 audio_frames;
    u8 pad10[4];
} FrameHdrB;

typedef struct HVQM4PlayerEx {
    /* 0x000 */ Stream_8045C970* file; /* opened by HVQM4StreamOpen, closed by HVQM4StreamClose */
    /* 0x004 */ u8 hdr[0x18];      /* the file header (0x44 bytes, hdr..audioInfo.samples_per_sec) starts with the "HVQM4 1.5" magic */
    /* 0x01C */ u32 total_gops;    /* the GOP count the player thread loops over */
    u8 pad20[8];
    /* 0x028 */ s32 usec_per_frame; /* copied to frameUsec at thread start; initAudio: samples per frame =
                                   * samples_per_sec * usec_per_frame / 1000000 */
    /* 0x02C */ u32 max_frame_size; /* the open reserves read_buff to it (the largest record) */
    u8 pad30[4];
    /* 0x034 */ s32 max_audio_record_size; /* HVQM4DecSoundMaxDecodeSize's argument of that name */
    /* 0x038 */ VideoInfo videoInfo; /* HVQM4InitSeqObj(&seqObj, &videoInfo) */
    /* 0x040 */ HVQM4AudioInfo audioInfo; /* HVQM4DecSoundCreate(&audioInfo) */
    /* 0x048 */ SeqObj seqObj;     /* the decoder context (hvqm4dec.h) */
    /* 0x054 */ s32 frame_width;  /* seqObj.frame_width, copied at open */
    /* 0x058 */ s32 frame_height; /* seqObj.frame_height, copied at open */
    /* 0x05C */ s32 bufCount;     /* the open's argument: HVQM4BufvCreate(frameBufSize, bufCount) video frames,
                                   * HVQM4BufaCreate(size, bufCount * 2) audio frames */
    /* 0x060 */ void* workbuff;    /* "hp->workbuff = (void *)HVQM4Alloc(OSRoundUp32B(worksize))" */
    /* 0x064 */ AList_8045D9B4* hBufv; /* the video frame pool ("hp->hBufv") */
    /* 0x068 */ AudioPool_8045DAE4* audioPool; /* the audio frame pool (initAudio: bufCount * 2 frames) */
    /* 0x06C */ HVQM4DecSound* decSound; /* HVQM4DecSoundCreate(&audioInfo); NULL without audio */
    /* 0x070 */ s32 audioTrack;  /* HVQM4DecSoundDecode's track argument; 0 at open */
    u8 pad74[4];
    /* 0x078 */ OSThread thread;   /* the player thread (OSCreateThread on playerThreadStack) */
    /* 0x390 */ u8* playerThreadStack; /* "hp->playerThreadStack = HVQM4Alloc(ssiz)" */
    /* 0x394 */ u32 read_buff_size; /* read_buff's capacity: grown to the record size rounded up to 0x8000 */
    /* 0x398 */ void* read_buff;   /* "hp->read_buff" */
    /* 0x39C */ s32 playing;         /* 1 from the first full video pool (with ready) until the GOP loop ends; HVQM4PlayerExGetAudio hands out
                                   * no audio frames while 0, and the thread end drains both pools only if it is set */
    /* 0x3A0 */ s32 running;       /* 1 from the open until the player thread returns (HVQM4PlayerExIsRunning) */
    /* 0x3A4 */ s32 buffering;     /* 1 from the open until the video pool first runs full (also after HVQM4PlayerExControlNormal
                                   * flushes): no frames are handed out meanwhile (fn_HVQM4PlayerExGetPicture, HVQM4PlayerExGetAudio, HVQM4PlayerIsFrameDue) */
    /* 0x3A8 */ s32 loop;          /* the player thread restarts from the first GOP while set */
    /* 0x3AC */ u32 mode;          /* the player thread's GOP stepping: 0 / 1 forward (1: wait for stepWait per frame
                                   * pair), 2 hold the GOP, 3 step forward, 4 step back (HVQM4PlayerThread) */
    /* 0x3B0 */ s32 var_skip_wait;
    /* 0x3B4 */ s32 shortGop;        /* 1 in modes 2-4 (hold / step): HVQM4PlayerDecodeGop stops after the GOP's first two record pairs */
    /* 0x3B8 */ s32 stepWait;        /* the player thread increments it per frame pair (mode 1) or per held GOP (mode 2) and waits
                                   * until HVQM4PlayerExControlNormal brings it back to 0 */
    /* 0x3BC */ s32 newestOnly;      /* fn_HVQM4PlayerExGetPicture / HVQM4PlayerExGetAudio release every queued frame but the newest; cleared by HVQM4PlayerExControlNormal */
    /* 0x3C0 */ s32 stop;          /* HVQM4PlayerExControlExit: every player loop returns */
    u8 pad3C4[8];
    /* 0x3CC */ u32 usecPerRetrace; /* VIGetTvFormat: 16683 (NTSC/MPAL 59.94 Hz) or 20000 (PAL 50 Hz) */
    /* 0x3D0 */ u32 retraceUsec;   /* HVQM4PlayerIsFrameDue: += usecPerRetrace per call, a frame is due once it reaches frameUsec */
    /* 0x3D4 */ u32 frameUsec;     /* usec_per_frame, copied at thread start */
    /* 0x3D8 */ void (*readyCallback)(struct HVQM4PlayerEx* hp, s32 arg); /* called once, with readyArg, when the video
                                   * pool first runs full (set by fn_HVQM4PlayerExSetReadyCallback) */
    /* 0x3DC */ s32 readyArg;
    /* 0x3E0 */ s32 ready;         /* set with the readyCallback call (HVQM4PlayerExIsReady) */
    /* 0x3E4 */ s32 frameBufSize; /* one YUV 4:2:0 picture, w*h + 2*(w/2)*(h/2): the video pool's buffer size */
    /* 0x3E8 */ HVQM4Buff* slot0;
    /* 0x3EC */ HVQM4Buff* slot1;
    /* 0x3F0 */ HVQM4Buff* slot2;
    /* 0x3F4 */ HVQM4Buff buff[3];
    /* 0x424 */ s32 videoLeft;       /* the video frames still queued when the GOP loop ends (HVQM4BufvGetCount) */
    /* 0x428 */ s32 audioLeft;       /* the audio frames still queued then (HVQM4BufaGetCount; 0 without audio or when stopped) */
    /* 0x42C */ s32 emptyFetches;    /* fn_HVQM4PlayerExGetPicture calls that found no decoded frame */
    /* 0x430 */ s32 measureTicks;    /* set at the end of the open: the thread times record reads / decodes (readTicks, decodeTicks)
                                   * and fn_HVQM4PlayerExGetPicture samples queuedFrames */
    /* 0x434 */ s32 readTicks;    /* OSGetTick delta around the last record read (while measureTicks) */
    /* 0x438 */ s32 decodeTicks;  /* OSGetTick delta around the last picture decode (while measureTicks) */
    /* 0x43C */ s32 queuedFrames;    /* the queued video frame count at the last fn_HVQM4PlayerExGetPicture call (while measureTicks) */
} HVQM4PlayerEx; /* size 0x440 */

typedef HVQM4PlayerEx* hHVQM4PlayerEx;

HVQM4Bufv* HVQM4BufvGetFree(AList_8045D9B4* pool); /* "HVQM4BufvGetFree(hp->hBufv)" (the open's asserts) */

/* The 8-byte header in front of each record of a GOP (pikmin hvqm_play.c RecHeader: mRecordType, mFrameFlags,
 * mDataSize). HVQM4PlayerDecodeGop reads one per record: type 1 = video (kind 0x10/0x20/0x30 = I/P/B picture), 0 = audio. */
typedef struct RecHeader {
    u16 type;
    u16 kind;
    u32 size;
} RecHeader;

/* The open players (HVQM4PlayerList): the open function links a 0xC node at the head, the close
 * function (HVQM4PlayerExClose) unlinks and frees the one whose player it closes. */
typedef struct HVQM4PlayerExNode {
    HVQM4PlayerEx* hp;
    struct HVQM4PlayerExNode* next;
    struct HVQM4PlayerExNode* prev;
} HVQM4PlayerExNode;
extern HVQM4PlayerExNode* HVQM4PlayerList;
extern s32 HVQM4PlayerShutdown; /* nonzero: every player loop stops (tested with each player's stop) */

/* The movie file reader (lib/gcpmemcard.c) */
void HVQM4StreamSetIdleCallback(Stream_8045C970* p, void (*idle)(void));                    /* the idle callback while a read waits */
Stream_8045C970* HVQM4StreamOpen(const char* path, void* cb, void* a, void* b); /* open; cb(a, b, status) on status changes */
s32 HVQM4StreamClose(Stream_8045C970* p);                            /* close */
s32 HVQM4StreamSeek(Stream_8045C970* p, u32 a);
s32 HVQM4StreamIsReading(Stream_8045C970* p);                            /* 1 while a read is in flight */
s32 HVQM4StreamRead(void* dst, s32 size, Stream_8045C970* stream);       /* read (dst NULL: skip); bytes read or -1 */
u32 HVQM4StreamTell(Stream_8045C970* p);                            /* the read position */
s32 HVQM4StreamGetDvdStatus(Stream_8045C970* p);                            /* DVDGetCommandBlockStatus of the file */
void HVQM4StreamSetAbort(void);
void HVQM4StreamClearAbort(void);
void HVQM4StreamUpdateStatus(Stream_8045C970* p);

/* 1 when a movie frame is due at this retrace (lib/gcpmemcard.c; lbhvqm polls it per retrace). */
s32 HVQM4PlayerIsFrameDue(HVQM4PlayerEx* p); /* 0 / 1; lbhvqm_DispThread compares signed */

/* The frame pools (lib/gcpmemcard.c) */
void HVQM4BufvSetFree(AList_8045D9B4* l, HVQM4Bufv* n);              /* back on the free ring */
void HVQM4BufvSetDisp(AList_8045D9B4* l, HVQM4Bufv* n);              /* queue a decoded frame */
HVQM4Bufv* HVQM4BufvGetDisp(AList_8045D9B4* l);                      /* take the oldest queued frame */
void HVQM4BufaSetFree(AudioPool_8045DAE4* l, AudioBuf_8045DAE4* n);  /* back on the free list */
AudioBuf_8045DAE4* HVQM4BufaGetFree(AudioPool_8045DAE4* l);          /* take a free frame */
void HVQM4BufaSetDisp(AudioPool_8045DAE4* l, AudioBuf_8045DAE4* n);  /* queue a filled frame */
AudioBuf_8045DAE4* HVQM4BufaGetDisp(AudioPool_8045DAE4* l);          /* take the oldest filled frame */
void HVQM4BufvSetInUse(HVQM4Bufv* b, u32 inUse);
void* HVQM4BufvCreate(u32 size, u32 count);
s32 HVQM4BufvDestroy(AList_8045D9B4* p);
u32 HVQM4BufvChkDisp(AList_8045D9B4* l);
u32 HVQM4BufvGetCount(AList_8045D9B4* l);
void* HVQM4BufaCreate(s32 size, u32 count);
u32 HVQM4BufaChkDisp(AudioPool_8045DAE4* l);
u32 HVQM4BufaGetCount(AudioPool_8045DAE4* l);
s32 HVQM4BufaDestroy(AudioPool_8045DAE4* p);
void* HVQM4BufvGetData(HVQM4Bufv* b);
HVQM4Bufv* fn_HVQM4PlayerExGetPicture(HVQM4PlayerEx* p);

/* The audio decoder (HVQM4 SDK names and forms, kar_wj HVQM4PlayerDx.h). */
HVQM4DecSound* HVQM4DecSoundCreate(HVQM4AudioInfo* info);
BOOL HVQM4DecSoundClose(HVQM4DecSound* handle);
u32 HVQM4DecSoundDecode(HVQM4DecSound* handle, RecHeader* rech, u32 samples, void* recd, s32 track, void* outp);
u32 HVQM4DecSoundMaxDecodeSize(HVQM4DecSound* handle, u32 max_audio_record_size, u32 tracks);
/* its decoders by format: 4-bit IMA ADPCM (one channel, two), 16-bit PCM (one channel, two), 8-bit delta PCM */
void HVQM4DecAdpcmMono(s32* state, void* recd, s16* dst, u32 kind, u32 samples, s32 track);
void HVQM4DecAdpcmStereo(s32* state, void* recd, s16* dst, u32 kind, u32 samples, s32 track);
void HVQM4DecPcmMono(u8* recd, u8* dst, u32 kind, s32 samples, s32 track);
void HVQM4DecPcmStereo(u8* recd, u8* dst, u32 kind, s32 samples, s32 track);
void HVQM4DecDeltaStereo(s32* state, u8* recd, s16* dst, u32 kind, u32 samples, s32 track);

/* The movie audio side (lbhvqm's audio stream): the sample rate of the open movie, the next filled audio frame, a
 * frame's byte count, and the frame handed back once played. */
u32 HVQM4PlayerExGetSampleRate(HVQM4PlayerEx* hp);
AudioBuf_8045DAE4* HVQM4PlayerExGetAudio(HVQM4PlayerEx* p);
u32 HVQM4BufaGetSize(AudioBuf_8045DAE4* a);
u16* HVQM4BufaGetData(AudioBuf_8045DAE4* a);
void HVQM4PlayerExReturnAudio(HVQM4PlayerEx* hp, AudioBuf_8045DAE4* a);

/* the player library's heap */
void* HVQM4DefaultAlloc(u32 size);
void HVQM4DefaultFree(void* ptr);
void* HVQM4Alloc(u32 size);
void HVQM4Free(void* p);

/* the player: open, start, control, close (lib/HVQM4PlayerDx.c and the files after it) */
void HVQM4PlayerShutdownStart(void);
void HVQM4PlayerShutdownWait(void);
void HVQM4PlayerInitAll(void);
void HVQM4PlayerClearList(void);
s32 HVQM4PlayerExStart(HVQM4PlayerEx* hp);
u32 HVQM4PlayerExIsRunning(HVQM4PlayerEx* hp);
s32 HVQM4PlayerExIsReady(HVQM4PlayerEx* hp); /* returns HVQM4PlayerEx.ready (s32); lbhvqm_GetPicture compares signed */
s32 HVQM4PlayerExClose(HVQM4PlayerEx* p, u32* out);
u32 HVQM4PlayerExGetWidth(HVQM4PlayerEx* hp);
u32 HVQM4PlayerExGetHeight(HVQM4PlayerEx* hp);
u32 HVQM4PlayerExGetMaxAudioTrack(HVQM4PlayerEx* hp);
s32 HVQM4PlayerExControlNormal(HVQM4PlayerEx* p);
s32 HVQM4PlayerExControlStep(HVQM4PlayerEx* hp);
s32 HVQM4PlayerExControlExit(HVQM4PlayerEx* hp);
void HVQM4PictureToTexture(u8* src, u8* dst, u32 w, u32 h);
s32 HVQM4PlayerRelease(HVQM4PlayerEx* p, s32* err);
void HVQM4PlayerExSetLoop(HVQM4PlayerEx* hp, u32 loop);
void fn_HVQM4PlayerExSetReadyCallback(HVQM4PlayerEx* hp, void (*fn)(HVQM4PlayerEx* hp, s32 arg), s32 arg);

#ifdef __cplusplus
}
#endif

#endif
