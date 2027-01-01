#include "types.h"
#include "dolphin/trk.h"

int TRKDoNotifyStopped(int cmdId)
{
    int result;
    int replyBufferId;
    int bufferId;
    MessageBuffer* buffer;

    result = TRKGetFreeBuffer(&bufferId, &buffer);

    if (result == 0) {
        if (result == 0) {
            if (cmdId == 0x90) {
                TRKTargetAddStopInfo(buffer);
            } else {
                TRKTargetAddExceptionInfo(buffer);
            }
        }

        result = TRKRequestSend(buffer, &replyBufferId, 2, 3, 1);

        if (result == 0) {
            TRKReleaseBuffer(replyBufferId);
        }

        TRKReleaseBuffer(bufferId);
    }

    return result;
}
