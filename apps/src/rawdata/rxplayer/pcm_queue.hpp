#pragma once

// The caller is the sole producer. Only the worker owns the ALSA handle.
// No calls into the video SDK, Opus, or a stream socket on the audio thread.
#include <algorithm>
#include <array>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstdio>
#include <mutex>
#include <thread>

class PcmQueue {
    using Timer = std::chrono::steady_clock;
    using Ms = std::chrono::milliseconds;
    static constexpr unsigned capacity = 6; // ceiling for startup bursts, no prefill
    struct Period {
        std::array<int16_t, 960*2> stereo;
        uint32_t seq;
        uint64_t pts;
        unsigned videoUs;
        Timer::time_point pushed;
    };
    std::array<Period, capacity> queue;
    unsigned first = 0, count = 0;
    bool sealed = false;
    std::atomic<bool> cancel{false};
    std::mutex mutex;
    std::condition_variable changed;
    std::thread worker;
    snd_pcm_t *pcm = nullptr;
    unsigned notices = 0;

    void event(const Period &p, const char *kind, long rc, int offset) {
        if (notices >= 12) return;
        ++notices;
        snd_pcm_sframes_t delay = -1;
        if (pcm && snd_pcm_delay(pcm, &delay) < 0) delay = -1;
        auto age = std::chrono::duration_cast<Ms>(Timer::now() - p.pushed);
        std::fprintf(stderr,
            "PCM %s seq=%u pts_us=%llu age_ms=%lld delay_frames=%ld video_us=%u rc=%ld offset=%d\n",
            kind, unsigned(p.seq), static_cast<unsigned long long>(p.pts),
            static_cast<long long>(age.count()), long(delay), p.videoUs, rc, offset);
    }

    void closePCM() {
        if (!pcm) return;
        snd_pcm_drop(pcm);
        snd_pcm_close(pcm);
        pcm = nullptr;
    }

    bool openPCM(const Period &p) {
        if (pcm) return true;
        int rc = snd_pcm_open(&pcm, "hw:0,0", SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK);
        if (rc < 0) {
            pcm = nullptr;
            event(p, "open", rc, 0);
            return false;
        }
        // Three packets requested. ALSA may round according to hardware limits.
        rc = snd_pcm_set_params(pcm, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED,
                                2, 48000, 0, 60000);
        if (rc < 0) {
            event(p, "setup", rc, 0);
            closePCM();
            return false;
        }
        return true;
    }

    void writePeriod(const Period &p) {
        int cursor = 0;
        if (openPCM(p)) {
            // Independent of video start-up latency. Limit each individual
            // writable wait and cap retries even on spurious wakeups.
            auto deadline = Timer::now() + Ms(32);
            unsigned stalls = 0;
            while (cursor < 960 && !cancel.load()) {
                auto n = snd_pcm_writei(pcm, p.stereo.data() + 2 * cursor, 960 - cursor);
                if (n > 0) {
                    if (n < 960 - cursor) ++shorts;
                    cursor += int(n);
                    continue;
                }
                auto now = Timer::now();
                if (now >= deadline || ++stalls > 64) {
                    ++timeouts;
                    event(p, "timeout", long(n), cursor);
                    break;
                }
                if (n == 0 || n == -EAGAIN) {
                    auto left = std::chrono::duration_cast<Ms>(deadline - now);
                    ++waits;
                    n = snd_pcm_wait(pcm, std::min(5, 1 + int(left.count())));
                    if (n >= 0 || n == -EAGAIN) continue;
                }
                if (n == -EINTR) continue;
                if (n == -EPIPE) {
                    ++xruns;
                    event(p, "xrun", long(n), cursor);
                    n = snd_pcm_prepare(pcm);
                    if (n >= 0) continue;
                }
                event(p, "error", long(n), cursor);
                closePCM();
                break;
            }
        }
        if (cursor == 960) ++submitted;
        else {
            ++errors;
            lost += 960 - cursor;
        }
    }

    void run() {
        for (;;) {
            Period p;
            {
                std::unique_lock<std::mutex> lock(mutex);
                changed.wait(lock, [this]{return count || sealed;});
                if (!count) break;
                p = queue[first];
                first = (first + 1) % capacity;
                --count;
            }
            writePeriod(p);
        }
        if (pcm && !cancel.load()) {
            auto deadline = Timer::now() + Ms(150);
            int rc;
            while ((rc = snd_pcm_drain(pcm)) == -EAGAIN || rc == -EINTR) {
                if (snd_pcm_state(pcm) == SND_PCM_STATE_SETUP) { rc = 0; break; }
                if (Timer::now() >= deadline) break;
                std::this_thread::sleep_for(Ms(2));
                // The ALSA device may finish draining between nonblocking calls.
                if (snd_pcm_state(pcm) == SND_PCM_STATE_SETUP) { rc = 0; break; }
            }
            if (rc < 0) {
                ++drainErrors;
                std::fprintf(stderr,"PCM drain rc=%d state=%d\n", rc, int(snd_pcm_state(pcm)));
            }
        }
        closePCM();
    }

public:
    std::atomic<unsigned> submitted{0}, errors{0}, shorts{0}, waits{0}, xruns{0};
    std::atomic<unsigned> timeouts{0}, lost{0}, overflows{0}, peak{0}, drainErrors{0};

    ~PcmQueue() { finish(false); }

    void push(const int16_t *samples, uint32_t seq, uint64_t pts, unsigned videoUs) {
        if (!worker.joinable()) {
            sealed = false;
            cancel.store(false);
            worker = std::thread(&PcmQueue::run, this);
        }
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (count == capacity) {
                // Keep recent audio on overload. Never block video on a full queue.
                first = (first + 1) % capacity;
                --count;
                ++errors;
                ++overflows;
                lost += 960;
            }
            Period &p = queue[(first + count) % capacity];
            std::copy_n(samples, p.stereo.size(), p.stereo.begin());
            p.seq = seq;
            p.pts = pts;
            p.videoUs = videoUs;
            p.pushed = Timer::now();
            if (++count > peak.load()) peak.store(count);
        }
        changed.notify_one();
    }

    // Only a clean EOF may drain a tail. A sequence discontinuity cancels
    // old PCM, then the next submitted period creates a fresh worker.
    void finish(bool drain) {
        if (!worker.joinable()) return;
        {
            std::lock_guard<std::mutex> lock(mutex);
            sealed = true;
            if (!drain) {
                cancel.store(true);
                errors += count;
                lost += count * 960;
                count = 0;
            }
        }
        changed.notify_one();
        worker.join();
    }
};
