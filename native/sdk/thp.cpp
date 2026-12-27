#include "sdk/thp.h"

#include <climits>
#include <cstring>

extern "C" {
#include <libavcodec/avcodec.h>
}

namespace {

// GX_TF_I8 stores each 8 x 4 tile contiguously, including the chroma planes.
void tile(void* dest, const u8* src, int stride, int width, int height) {
    auto* out = static_cast<u8*>(dest);
    for (int y = 0; y < height; y += 4) {
        for (int x = 0; x < width; x += 8) {
            for (int row = 0; row < 4; ++row) {
                std::memcpy(out, src + (y + row) * stride + x, 8);
                out += 8;
            }
        }
    }
}

struct Decoder {
    AVCodecContext* context{};
    AVPacket* packet{};
    AVFrame* frame{};

    ~Decoder() {
        av_frame_free(&frame);
        av_packet_free(&packet);
        avcodec_free_context(&context);
    }

    bool init() {
        if (context) return true;
        // THP omits JPEG byte stuffing and restart markers. In particular,
        // the staff roll resets predictors at row boundaries without markers.
        const auto* codec = avcodec_find_decoder(AV_CODEC_ID_THP);
        if (!codec) return false;
        if (!packet) packet = av_packet_alloc();
        if (!frame) frame = av_frame_alloc();
        if (!packet || !frame) return false;
        context = avcodec_alloc_context3(codec);
        if (!context) return false;
        context->err_recognition = AV_EF_EXPLODE;
        context->max_pixels = 1024 * 1024;
        if (avcodec_open2(context, codec, nullptr) < 0) {
            avcodec_free_context(&context);
            return false;
        }
        return true;
    }

    s32 decode(const u8* data, void* y, void* u, void* v, const THPVideoWork& work) {
        if (!context) return 29;
        if (!work.width || !work.height || work.width > 1024 || work.height > 1024 ||
            work.width % 16 || work.height % 8) return 1;
        if (work.size < 4 || work.size > INT_MAX || data[0] != 0xff || data[1] != 0xd8) return 3;
        // The video component may have up to three alignment bytes after EOI.
        u32 end = work.size;
        while (end >= 4 && work.size - end <= 3 &&
               (data[end - 2] != 0xff || data[end - 1] != 0xd9)) --end;
        if (end < 4 || work.size - end > 3) return 3;

        // AVPacket also supplies the zero padding required by the bit reader.
        if (av_new_packet(packet, end) < 0) return 6;
        std::memcpy(packet->data, data, end);
        const int result = avcodec_send_packet(context, packet);
        av_packet_unref(packet);
        if (result < 0 || avcodec_receive_frame(context, frame) < 0) {
            avcodec_flush_buffers(context);
            return 3;
        }
        const int width = frame->width;
        const int height = frame->height;
        const bool valid = width == int(work.width) && height == int(work.height) &&
                           (frame->format == AV_PIX_FMT_YUVJ420P || frame->format == AV_PIX_FMT_YUV420P);
        if (valid) {
            tile(y, frame->data[0], frame->linesize[0], width, height);
            tile(u, frame->data[1], frame->linesize[1], width / 2, height / 2);
            tile(v, frame->data[2], frame->linesize[2], width / 2, height / 2);
        }
        av_frame_unref(frame);
        return valid ? 0 : 1;
    }
};

Decoder decoder;

} // namespace

extern "C" BOOL THPInit() { return decoder.init(); }

extern "C" s32 THPVideoDecode(void* data, void* y, void* u, void* v, void* work) {
    if (!data) return 25;
    if (!y || !u || !v) return 27;
    if (!work) return 26;
    return decoder.decode(static_cast<const u8*>(data), y, u, v, *static_cast<THPVideoWork*>(work));
}

// The silent host never starts the movie audio thread or consumes a sample.
extern "C" u32 THPAudioDecode(s16*, u8*, s32) { return 0; }
