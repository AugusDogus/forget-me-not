#include "sdk/thp.h"
#include "sdk/audio.h"
#include "sdk/decoder.h"

#include <climits>
#include <cstring>

extern "C" {
#include <libavutil/intreadwrite.h>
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

struct VideoDecoder : awl::Decoder {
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
        if (!receive()) return 3;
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

VideoDecoder video;
awl::Decoder audio;

} // namespace

// THP omits JPEG byte stuffing and restart markers. In particular,
// the staff roll resets predictors at row boundaries without markers.
extern "C" BOOL THPInit() { return video.init(AV_CODEC_ID_THP); }

extern "C" s32 THPVideoDecode(void* data, void* y, void* u, void* v, void* work) {
    if (!data) return 25;
    if (!y || !u || !v) return 27;
    if (!work) return 26;
    return video.decode(static_cast<const u8*>(data), y, u, v, *static_cast<THPVideoWork*>(work));
}

extern "C" u32 THPAudioDecode(s16* output, const u8* data, const THPAudioWork* work) {
    // A THP record reserves both channels' coefficients and histories even in mono.
    constexpr u32 header = 80;
    if (!output || !data || !work || work->size < header) return 0;
    const u32 offset = AV_RB32(data);
    const u32 samples = AV_RB32(data + 4);
    const u32 channels = offset ? 2 : 1;
    if (!samples || samples > work->maxSamples || samples > INT_MAX || channels != work->channels) return 0;
    const u32 bytes = ((samples + 13) / 14) * 8;
    if ((offset && offset != bytes) || bytes > (work->size - header) / channels) return 0;
    if (!work->frequency || work->frequency > INT_MAX ||
        !audio.init(AV_CODEC_ID_ADPCM_THP, channels, work->frequency)) return 0;

    // FFmpeg expects one coefficient table and one history per active channel.
    const u32 size = 8 + channels * (36 + bytes);
    if (size > INT_MAX || av_new_packet(audio.packet, size) < 0) return 0;
    if (channels == 2) {
        std::memcpy(audio.packet->data, data, size);
    } else {
        std::memcpy(audio.packet->data, data, 40);
        std::memcpy(audio.packet->data + 40, data + 72, 4);
        std::memcpy(audio.packet->data + 44, data + header, bytes);
    }
    if (!audio.receive()) return 0;
    const AVFrame& frame = *audio.frame;
    const bool valid = frame.format == AV_SAMPLE_FMT_S16P && frame.nb_samples == int(samples) &&
                       frame.ch_layout.nb_channels == int(channels);
    if (valid) {
        const auto* left = reinterpret_cast<const s16*>(frame.data[0]);
        const auto* right = reinterpret_cast<const s16*>(frame.data[channels - 1]);
        for (u32 i = 0; i < samples; ++i) {
            output[i * 2] = left[i];
            output[i * 2 + 1] = right[i];
        }
    }
    av_frame_unref(audio.frame);
    return valid ? samples : 0;
}

extern "C" void THPSubmitAudio(const s16* data, u32 samples, u32 rate) {
    awl::audio::movie({data, std::size_t(samples) * 2}, rate);
}

extern "C" void THPStopAudio() {
    awl::audio::stopMovie();
    avcodec_free_context(&audio.context);
}
