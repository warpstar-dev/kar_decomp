#include "types.h"

#include "dolphin/trk/msgbuf.h"

#include "msl/string.h"

#include "dolphin/trk.h"

int TRKSuppAccessFile(u32 file_handle, u8* data, u32* count, int* io_result, BOOL need_reply, BOOL read)
{
    u8 replyIOResult;
    u32 replyLength;
    TRKReply pkt;
    MessageBuffer* replyBuffer;
    int replyBufferId;
    int error;
    u32 length;
    u32 i;
    BOOL exit;
    u8 command;
    int bufferId;
    MessageBuffer* buffer;

    if (data == NULL || *count == 0) {
        return 2;
    }

    exit = FALSE;
    *io_result = 0;
    i = 0;
    error = 0;
    while (!exit && i < *count && error == 0 && *io_result == 0) {
        memset(&pkt, 0, 0x40);
        if (*count - i > 0x800) {
            length = 0x800;
        } else {
            length = *count - i;
        }

        command = 0xD0;
        if (read) {
            command = 0xD1;
        }
        pkt.fCommand = command;
        pkt.fLength = read ? 0x40 : length + 0x40;
        pkt.u.access.fHandle = file_handle;
        pkt.u.access.fCount = length;

        TRKGetFreeBuffer(&bufferId, &buffer);
        error = TRKAppendBuffer_ui8(buffer, (u8*)&pkt, 0x40);

        if (!read && error == 0) {
            error = TRKAppendBuffer_ui8(buffer, data + i, length);
        }

        if (error == 0) {
            if (need_reply) {
                error = TRKRequestSend(buffer, &replyBufferId, read ? 5 : 5, 3, !(read && file_handle == 0));
                if (error == 0) {
                    replyBuffer = TRKGetBuffer(replyBufferId);
                }

                replyLength = replyBuffer->fMsg.u.result.fLength;
                replyIOResult = replyBuffer->fMsg.u.result.fIOResult;

                if (read && error == 0 && replyLength <= length) {
                    TRKSetBufferPosition(replyBuffer, 0x40);
                    error = TRKReadBuffer_ui8(replyBuffer, data + i, replyLength);
                    if (error == 0x302) {
                        error = 0;
                    }
                }

                if (replyLength != length) {
                    if ((!read || replyLength >= length) && replyIOResult == 0) {
                        replyIOResult = 1;
                    }
                    length = replyLength;
                    exit = TRUE;
                }

                *io_result = (u8)replyIOResult;
                TRKReleaseBuffer(replyBufferId);
            } else {
                error = TRKMessageSend(buffer);
            }
        }

        TRKReleaseBuffer(bufferId);
        i += length;
    }

    *count = i;
    return error;
}

int TRKRequestSend(MessageBuffer* msgBuf, int* bufferId, u32 p1, u32 p2, int p3)
{
    int error = 0;
    MessageBuffer* buffer;
    u32 counter;
    int count;
    u8 msgCmd;
    int msgReplyError;
    BOOL badReply = TRUE;

    *bufferId = -1;

    for (count = p2 + 1; count != 0 && *bufferId == -1 && error == 0; count--) {
        MWTRACE(1, "Calling MessageSend\n");
        error = TRKMessageSend(msgBuf);
        if (error == 0) {

            if (p3) {
                counter = 0;
            }

            while (TRUE) {
                do {
                    *bufferId = TRKTestForPacket();
                    if (*bufferId != -1)
                        break;
                } while (!p3 || ++counter < 79999980);

                if (*bufferId == -1)
                    break;

                badReply = 0;

                buffer = TRKGetBuffer(*bufferId);
                TRKSetBufferPosition(buffer, 0);
                OutputData(&buffer->fData[0], buffer->fLength);
                msgCmd = buffer->fMsg.fCommand;
                MWTRACE(1, "msg_command : 0x%02x hdr->cmdID 0x%02x\n", msgCmd, msgCmd);

                if (msgCmd >= 0x80)
                    break;

                TRKProcessInput(*bufferId);
                *bufferId = -1;
            }

            if (*bufferId != -1) {
                if (buffer->fLength < 0x40) {
                    badReply = TRUE;
                }
                if (error == 0 && !badReply) {
                    msgReplyError = buffer->fMsg.u.fError;
                    MWTRACE(1, "msg_error : 0x%02x\n", msgReplyError);
                }
                if (error == 0 && !badReply) {
                    if ((int)msgCmd != 0x80 || msgReplyError != 0) {
                        MWTRACE(8, "RequestSend : Bad ack or non ack received msg_command : 0x%02x msg_error 0x%02x\n\0\0\0", msgCmd,
                                msgReplyError);
                        badReply = TRUE;
                    }
                }
                if (error != 0 || badReply) {
                    TRKReleaseBuffer(*bufferId);
                    *bufferId = -1;
                }
            }
        }
    }

    if (*bufferId == -1) {
        error = 0x800;
    }

    return error;
}

int HandleOpenFileSupportRequest(const char* name, u8 mode, u32* handle, int* io_result)
{
    int replyBufferId;
    int bufferId;
    MessageBuffer* buffer;
    TRKReply pkt;
    int error;
    MessageBuffer* reply;

    memset(&pkt, 0, 0x40);
    *handle = 0;
    pkt.fCommand = 0xD2;
    pkt.fLength = strlen(name) + 0x41;
    pkt.u.open.fMode = mode;
    pkt.u.open.fNameLength = strlen(name) + 1;

    TRKGetFreeBuffer(&bufferId, &buffer);
    error = TRKAppendBuffer_ui8(buffer, (u8*)&pkt, 0x40);
    if (error == 0) {
        error = TRKAppendBuffer_ui8(buffer, (u8*)name, strlen(name) + 1);
    }

    if (error == 0) {
        *io_result = 0;
        error = TRKRequestSend(buffer, &replyBufferId, 7, 3, 0);
        if (error == 0) {
            reply = TRKGetBuffer(replyBufferId);
        }
        *io_result = reply->fMsg.u.result.fIOResult;
        *handle = reply->fMsg.u.result.fHandle;
        TRKReleaseBuffer(replyBufferId);
    }

    TRKReleaseBuffer(bufferId);
    return error;
}

int HandleCloseFileSupportRequest(u32 handle, int* io_result)
{
    int replyBufferId;
    int bufferId;
    MessageBuffer* buffer;
    TRKReply pkt;
    int error;
    MessageBuffer* reply;

    memset(&pkt, 0, 0x40);
    pkt.fCommand = 0xD3;
    pkt.fLength = 0x40;
    pkt.u.file.fHandle = handle;

    error = TRKGetFreeBuffer(&bufferId, &buffer);
    if (error == 0) {
        error = TRKAppendBuffer_ui8(buffer, (u8*)&pkt, 0x40);
    }

    if (error == 0) {
        *io_result = 0;
        error = TRKRequestSend(buffer, &replyBufferId, 3, 3, 0);
        if (error == 0) {
            reply = TRKGetBuffer(replyBufferId);
        }
        if (error == 0) {
            *io_result = reply->fMsg.u.result.fIOResult;
        }
        TRKReleaseBuffer(replyBufferId);
    }

    TRKReleaseBuffer(bufferId);
    return error;
}

int HandlePositionFileSupportRequest(u32 handle, u32* position, u8 mode, int* io_result)
{
    int replyBufferId;
    int bufferId;
    MessageBuffer* buffer;
    TRKReply pkt;
    int error;
    MessageBuffer* reply;

    memset(&pkt, 0, 0x40);
    pkt.fCommand = 0xD4;
    pkt.fLength = 0x40;
    pkt.u.file.fHandle = handle;
    pkt.u.file.fPosition = *position;
    pkt.u.file.fMode = mode;

    error = TRKGetFreeBuffer(&bufferId, &buffer);
    if (error == 0) {
        error = TRKAppendBuffer_ui8(buffer, (u8*)&pkt, 0x40);
    }

    if (error == 0) {
        *io_result = 0;
        *position = -1;
        error = TRKRequestSend(buffer, &replyBufferId, 3, 3, 0);
        if (error == 0) {
            reply = TRKGetBuffer(replyBufferId);
            if (reply != NULL) {
                *io_result = reply->fMsg.u.result.fIOResult;
                *position = reply->fMsg.u.result.fPosition;
            }
        }
        TRKReleaseBuffer(replyBufferId);
    }

    TRKReleaseBuffer(bufferId);
    return error;
}
