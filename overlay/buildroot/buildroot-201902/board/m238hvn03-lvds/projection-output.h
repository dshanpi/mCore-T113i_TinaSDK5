#pragma once

#include <cstdint>
#include <cstdio>
#include <stdexcept>
#include <vector>

#ifndef PROJECTION_CAPTURE
#include <alsa/asoundlib.h>
#include <sdk_player/AWStreamPlayer.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <sys/ioctl.h>
#include <unistd.h>
#endif

struct ProjectionDisplaySize {
    unsigned width;
    unsigned height;
};

inline ProjectionDisplaySize projectionDisplaySize()
{
    ProjectionDisplaySize size{1920, 1080};
#ifndef PROJECTION_CAPTURE
    int fd = open("/dev/fb0", O_RDONLY | O_CLOEXEC);
    fb_var_screeninfo info{};
    bool valid = fd >= 0 && ioctl(fd, FBIOGET_VSCREENINFO, &info) == 0 &&
                 info.xres > 0 && info.xres <= 4096 &&
                 info.yres > 0 && info.yres <= 4096;
    if (fd >= 0) close(fd);
    if (valid) {
        size = {info.xres, info.yres};
    } else {
        fprintf(stderr, "Cannot query /dev/fb0 size; using 1920x1080 fallback\n");
    }
#endif
    return size;
}

// Some adapters split a large Annex B NAL across multiple USB messages.
class Output {
    ProjectionDisplaySize displaySize;
    std::vector<unsigned char> pending;
    unsigned zeros = 0;
    unsigned count = 0;
    unsigned rate = 0, channels = 0;

#ifdef PROJECTION_CAPTURE
    FILE *h264 = nullptr, *pcm = nullptr;
#else
    awstreamplayer::AWStreamPlayer *decoder = nullptr;
    snd_pcm_t *pcm = nullptr;
#endif

    void submit()
    {
        if (pending.size() < 5) return;
#ifdef PROJECTION_CAPTURE
        if (!h264) h264 = fopen("received.h264", "ab");
        if (!h264 || fwrite(pending.data(), 1, pending.size(), h264) != pending.size())
            throw std::runtime_error("H.264 capture failed");
#else
        if (!decoder) {
            awstreamplayer::PlayerParam params{};
            params.dispW = displaySize.width;
            params.dispH = displaySize.height;
            params.zorder = 20;
            params.codecType = awstreamplayer::CODEC_H264;
            // Zero src/crop sizes let the decoder use the H.264 SPS dimensions.
            fprintf(stderr, "Video display rectangle: 0,0 %ux%u\n",
                    params.dispW, params.dispH);
            decoder = awstreamplayer::AWStreamPlayer::create(&params);
            if (!decoder) throw std::runtime_error("Failed to create AWStreamPlayer");
        }
        // This BSP's synchronous entry point has no reliable return value.
        decoder->decodeFrameDrectly(pending.data(), pending.size());
#endif
        if (++count == 1 || count % 300 == 0)
            fprintf(stderr, "H.264 NAL units submitted: %u\n", count);
    }

    void closeVideo()
    {
#ifdef PROJECTION_CAPTURE
        if (h264) fclose(h264);
        h264 = nullptr;
#else
        if (decoder) {
            // In the synchronous path the BSP destructor skips hidePicture_DE.
            decoder->resetPPS();
            awstreamplayer::AWStreamPlayer::destroy(decoder);
            decoder = nullptr;
        }
#endif
    }

    void closeAudio()
    {
        if (!pcm) return;
#ifdef PROJECTION_CAPTURE
        fclose(pcm);
#else
        snd_pcm_drop(pcm);
        snd_pcm_close(pcm);
#endif
        pcm = nullptr;
    }

public:
    explicit Output(ProjectionDisplaySize size = projectionDisplaySize())
        : displaySize(size) {}

    ~Output()
    {
        closeAudio();
        closeVideo();
    }

    void reset()
    {
        if (!pending.empty()) submit();
        pending.clear();
        zeros = count = 0;
        closeAudio();
        closeVideo();
    }

    void video(const unsigned char *src, size_t size)
    {
        for (size_t i = 0; i < size; ++i) {
            unsigned char c = src[i];
            if (!c) {
                if (++zeros > 2 * 1024 * 1024) throw std::runtime_error("Invalid zero run");
                continue;
            }
            if (c == 1 && zeros >= 2) {
                submit();
                pending.assign({0, 0, 0, 1});
            } else if (!pending.empty()) {
                if (pending.size() + zeros + 1 > 2 * 1024 * 1024)
                    throw std::runtime_error("Oversized H.264 NAL");
                pending.insert(pending.end(), zeros, 0);
                pending.push_back(c);
            }
            zeros = 0;
        }
    }

    // The wireless stream has explicit access-unit boundaries, unlike USB chunks.
    void finishUnit()
    {
        if (!pending.empty()) submit();
        pending.clear();
        zeros = 0;
    }

    void audio(unsigned format, const unsigned char *data, size_t size)
    {
        // One-byte messages are control events. Four-byte messages set volume ramps.
        if (size == 1) {
            if (*data == 2) closeAudio();
            return;
        }
        static const unsigned rates[] = {0, 44100, 44100, 8000, 48000, 16000, 24000, 16000};
        static const unsigned widths[] = {0, 2, 2, 1, 2, 1, 1, 2};
        if (size == 4 || !format || format >= 8 || size % (2 * widths[format])) return;
        if (rate != rates[format] || channels != widths[format]) {
            closeAudio();
            rate = rates[format];
            channels = widths[format];
        }
#ifdef PROJECTION_CAPTURE
        if (!pcm) pcm = fopen("received.pcm", "ab");
        if (!pcm || fwrite(data, 1, size, pcm) != size)
            throw std::runtime_error("PCM capture failed");
#else
        if (!pcm) {
            int err = snd_pcm_open(&pcm, "default", SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK);
            if (err < 0) {
                pcm = nullptr;
                fprintf(stderr, "ALSA open: %s\n", snd_strerror(err));
                return;
            }
            err = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                                     channels, rate, 1, 80000);
            if (err < 0) {
                fprintf(stderr, "ALSA format: %s\n", snd_strerror(err));
                closeAudio();
                return;
            }
        }
        const unsigned stride = 2 * channels;
        unsigned retries = 0;
        while (size) {
            snd_pcm_sframes_t n = snd_pcm_writei(pcm, data, size / stride);
            if (n <= 0 && ++retries > 3) return;
            if (n == -EAGAIN || n == 0) {
                if (snd_pcm_wait(pcm, 15) <= 0) return;
            } else if (n < 0) {
                if (n != -EPIPE || snd_pcm_prepare(pcm) < 0) {
                    closeAudio();
                    return;
                }
            } else {
                data += n * stride;
                size -= n * stride;
            }
        }
#endif
    }
};
