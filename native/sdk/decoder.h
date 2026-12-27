#pragma once

extern "C" {
#include <libavcodec/avcodec.h>
}

namespace awl {
// Each decoder owns its packet storage, frame and codec history. THP video,
// movie audio and DVD audio can be active at the same time.
struct Decoder {
    AVCodecContext* context{};
    AVPacket* packet{};
    AVFrame* frame{};

    Decoder() = default;
    Decoder(const Decoder&) = delete;
    Decoder& operator=(const Decoder&) = delete;

    ~Decoder() {
        av_frame_free(&frame);
        av_packet_free(&packet);
        avcodec_free_context(&context);
    }

    bool init(AVCodecID id, int channels = 0, int frequency = 0) {
        if (context && context->codec_id == id && context->ch_layout.nb_channels == channels &&
            context->sample_rate == frequency) return true;
        avcodec_free_context(&context);
        const auto* codec = avcodec_find_decoder(id);
        if (!codec) return false;
        if (!packet) packet = av_packet_alloc();
        if (!frame) frame = av_frame_alloc();
        if (!packet || !frame) return false;
        context = avcodec_alloc_context3(codec);
        if (!context) return false;
        if (channels) {
            av_channel_layout_default(&context->ch_layout, channels);
            context->sample_rate = frequency;
        }
        context->err_recognition = AV_EF_EXPLODE;
        context->max_pixels = 1024 * 1024;
        if (avcodec_open2(context, codec, nullptr) < 0) {
            avcodec_free_context(&context);
            return false;
        }
        return true;
    }

    bool receive() {
        const int result = avcodec_send_packet(context, packet);
        av_packet_unref(packet);
        if (result < 0 || avcodec_receive_frame(context, frame) < 0) {
            avcodec_flush_buffers(context);
            return false;
        }
        return true;
    }
};
} // namespace awl
