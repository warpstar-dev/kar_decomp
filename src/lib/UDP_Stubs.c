#include "types.h"
#include "dolphin/trk.h"

__declspec(weak) int udp_cc_initialize(void* inputPendingPtrRef, void (*monitorCallback)(s16 interrupt, struct OSContext* context)) {
    return -1;
}

__declspec(weak) int udp_cc_shutdown(void) {
    return -1;
}

__declspec(weak) int udp_cc_open(void) {
    return -1;
}

__declspec(weak) int udp_cc_close(void) {
    return -1;
}

__declspec(weak) int udp_cc_read(u8* buf, int length) {
    return 0;
}

__declspec(weak) int udp_cc_write(const void* data, u32 length) {
    return 0;
}

__declspec(weak) int udp_cc_peek(void) {
    return 0;
}

__declspec(weak) int udp_cc_pre_continue(void) {
    return -1;
}

__declspec(weak) int udp_cc_post_stop(void) {
    return -1;
}
