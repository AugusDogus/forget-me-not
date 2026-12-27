#include "dolphin/os.h"
#include "dolphin/types.h"
#include "game/LinkWorker.h"

extern "C" {
s32 GBAReset(s32 channel, u8* status);
s32 GBAGetStatus(s32 channel, u8* status);
s32 GBARead(s32 channel, u8* data, u8* status);
s32 GBAWrite(s32 channel, u8* data, u8* status);
s64 OSGetTime();
}

inline BOOL LinkWorker::ReadId() {
    result = GBAGetStatus(channel, &status);
    if (result != 0) {
        return FALSE;
    }
    if (status != 0x28) {
        return FALSE;
    }
    u32 id;
    result = GBARead(channel, reinterpret_cast<u8*>(&id), &status);
    if (result != 0) {
        return FALSE;
    }
    remoteId = id;
    return TRUE;
}

inline BOOL LinkWorker::WriteId() {
    result = GBAGetStatus(channel, &status);
    if (result != 0) {
        return FALSE;
    }
    if (status != 0x20) {
        return FALSE;
    }
    result = GBAWrite(channel, reinterpret_cast<u8*>(&gGbaLinkWorker->localId), &status);
    if (result != 0) {
        return FALSE;
    }
    result = GBAGetStatus(channel, &status);
    if (result != 0) {
        return FALSE;
    }
    if (status != 0x30) {
        return FALSE;
    }
    return TRUE;
}

inline s32 LinkWorker::Connect() {
    result = GBAReset(channel, &status);
    if (result != 0) {
        return 1;
    }
    if (!ReadId()) {
        return 1;
    }
    if (remoteId != gGbaLinkWorker->firstId && remoteId != gGbaLinkWorker->secondId) {
        return 2;
    }
    if (!WriteId()) {
        return 1;
    }
    return 0;
}

inline BOOL LinkWorker::Failed() const {
    BOOL failed = FALSE;
    if (result != 0 || (status & 0x30) != 0x30) {
        failed = TRUE;
    }
    return failed;
}

inline BOOL LinkWorker::PollFailed() {
    result = GBAGetStatus(channel, &status);
    return Failed();
}

inline BOOL LinkWorker::WriteFailed(u8* data) {
    result = GBAWrite(channel, data, &status);
    return Failed();
}

inline BOOL LinkWorker::ReadFailed(u8* data) {
    result = GBARead(channel, data, &status);
    return Failed();
}

enum LinkResult {
    LinkComplete = 0,
    UnknownGame = 1,
    ChecksumError = 2,
    UnexpectedReply = 3,
    SendError = 5,
    ReceiveError = 6,
    VerifyError = 7,
    LinkPending = 11,
    RetryLater = 12
};

// Preserve the original source line numbers reported by the transfer thread.
static inline s32 Error(s32 line, LinkResult code) {
    OSReport("error %d\n", line);
    return code;
}

static inline u16 Word(const u8* data) {
    return data[0] | (data[1] << 8);
}

static inline void Packet(u8* data, u8 op, u32 value) {
    data[0] = op;
    data[1] = 0;
    data[2] = value;
    data[3] = value >> 8;
}

extern "C" s32 StepGbaLinkCommand(LinkWorker* link, LinkCommand* request, LinkProgress* progress) {
    u8 outgoing[4];
    u8 incoming[4];
    switch (static_cast<s32>(request->operation)) {
    case LinkCommand::Connect: {
        s32 result = link->Connect();
        if (result == 2) {
            return Error(952, UnknownGame);
        }
        s32 code = RetryLater;
        if (result == 0) {
            code = LinkComplete;
        }
        return code;
    }
    case LinkCommand::Send:
        if (progress->phase == LinkProgress::Start) {
            Packet(outgoing, 'A', request->words);
            if (link->WriteFailed(outgoing)) {
                return Error(978, SendError);
            }
            if (link->status & LinkWorker::ReplyReady) {
                return Error(983, UnexpectedReply);
            }
            if (link->PollFailed()) {
                return Error(992, SendError);
            }
            if (!(link->status & LinkWorker::ReplyReady)) {
                return LinkPending;
            }
            if (link->ReadFailed(incoming)) {
                return Error(1003, SendError);
            }
            if (incoming[0] != 'C') {
                return Error(1008, SendError);
            }
            ++progress->phase;
            link->started = OSGetTime();
            return LinkPending;
        }
        if (progress->phase == LinkProgress::Data) {
            if (link->PollFailed()) {
                return Error(1024, SendError);
            }
            if (link->status & LinkWorker::ReplyReady) {
                return Error(1029, UnexpectedReply);
            }
            u32 index = progress->index;
            const u8* data = request->data + index * 2;
            outgoing[0] = 'D';
            outgoing[1] = index;
            outgoing[2] = data[0];
            outgoing[3] = data[1];
            request->checksum += Word(data);
            ++link->progress;
            progress->Advance(*request);
            if (link->WriteFailed(outgoing)) {
                return Error(1052, SendError);
            }
            if (link->status & LinkWorker::ReplyReady) {
                return Error(1057, UnexpectedReply);
            }
            link->started = OSGetTime();
            return LinkPending;
        }
        if (progress->phase == LinkProgress::Checksum) {
            if (link->PollFailed()) {
                return Error(1072, SendError);
            }
            if (link->status & LinkWorker::ReplyReady) {
                return Error(1077, UnexpectedReply);
            }
            Packet(outgoing, 'E', request->checksum);
            ++progress->phase;
            if (link->WriteFailed(outgoing)) {
                return Error(1090, SendError);
            }
            if (link->status & LinkWorker::ReplyReady) {
                return Error(1095, UnexpectedReply);
            }
            link->started = OSGetTime();
            return LinkPending;
        }
        OSReport("waiting checksum reply\n");
        if (link->PollFailed()) {
            return Error(1109, SendError);
        }
        if (!(link->status & LinkWorker::ReplyReady)) {
            OSReport("retried\n");
            return LinkPending;
        }
        if (link->ReadFailed(incoming)) {
            return Error(1122, SendError);
        }
        if (incoming[0] != 'F') {
            return Error(1127, ChecksumError);
        }
        return LinkComplete;

    case LinkCommand::Receive:
    case LinkCommand::Verify:
        if (progress->phase == LinkProgress::Start) {
            progress->index = 0;
            Packet(outgoing, 'B', request->words);
            if (link->WriteFailed(outgoing)) {
                return Error(1153, ReceiveError);
            }
            if (link->PollFailed()) {
                return Error(1167, ReceiveError);
            }
            if (!(link->status & LinkWorker::ReplyReady)) {
                return LinkPending;
            }
            if (link->ReadFailed(incoming)) {
                return Error(1181, ReceiveError);
            }
            if (incoming[0] != 'C') {
                return Error(1186, ReceiveError);
            }
            ++progress->phase;
            link->started = OSGetTime();
            return LinkPending;
        }
        if (progress->phase == LinkProgress::Data) {
            if (link->PollFailed()) {
                return Error(1203, ReceiveError);
            }
            if (!(link->status & LinkWorker::ReplyReady)) {
                return LinkPending;
            }
            if (link->ReadFailed(incoming)) {
                return Error(1216, ReceiveError);
            }
            if (incoming[0] != 'D') {
                return Error(1222, ReceiveError);
            }
            if (static_cast<u8>(progress->index) != incoming[1]) {
                return Error(1226, ReceiveError);
            }
            if (request->operation == LinkCommand::Verify) {
                const u8* data = request->data + progress->index * 2;
                BOOL same = FALSE;
                if (data[0] == incoming[2] && data[1] == incoming[3]) {
                    same = TRUE;
                }
                if (!same) {
                    return Error(1235, VerifyError);
                }
            } else {
                u8* data = request->data + progress->index * 2;
                data[0] = incoming[2];
                data[1] = incoming[3];
                ++link->progress;
            }
            request->checksum += Word(request->data + progress->index * 2);
            progress->Advance(*request);
            link->started = OSGetTime();
            return LinkPending;
        }
        if (link->PollFailed()) {
            return Error(1266, ReceiveError);
        }
        if (!(link->status & LinkWorker::ReplyReady)) {
            return LinkPending;
        }
        if (link->ReadFailed(incoming)) {
            return Error(1278, ReceiveError);
        }
        if (incoming[0] != 'E') {
            return Error(1284, ReceiveError);
        }
        if (request->checksum != Word(incoming + 2)) {
            return Error(1288, ChecksumError);
        }
        Packet(outgoing, 'F', 0);
        if (link->WriteFailed(outgoing)) {
            return Error(1297, ReceiveError);
        }
        if (link->status & LinkWorker::ReplyReady) {
            return Error(1301, ReceiveError);
        }
        return LinkComplete;
    }
    return LinkComplete;
}
