#include "types.h"
#include "dolphin/trk.h"

int TRKMessageSend(MessageBuffer* msg) {
    int result = TRKWriteUARTN(msg->fData, msg->fLength);
    MWTRACE(1, "MessageSend : cc_write returned %ld\n", result);
    return 0;
}
