// Host-side tests for the same PCM worker built on the receiver.
#include <algorithm>
#include <array>
#include <atomic>
#include <cassert>
#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <thread>
#include <vector>

enum { SND_PCM_STATE_SETUP = 1, SND_PCM_STATE_RUNNING = 3 };
struct Fake {
    std::deque<int> writes, waits, drains, states;
    std::vector<int16_t> sent;
    int prepared = 0, opened = 0, closed = 0, drained = 0;
    int setup = 0, openResult = 0, recover = 0;
    int state = SND_PCM_STATE_RUNNING;
    bool stuck = false, spurious = false;
};
static Fake hw;
static std::atomic<bool> gate{false}, entered{false};
using snd_pcm_t = Fake;
using snd_pcm_sframes_t = long;
enum {
    SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK, SND_PCM_FORMAT_S16_LE, SND_PCM_ACCESS_RW_INTERLEAVED
};
static int take(std::deque<int> &q, int fallback) {
    if (q.empty()) return fallback;
    int v=q.front();
    q.pop_front();
    return v;
}
static int snd_pcm_open(Fake **pcm, const char *, int mode, int flags) {
    assert(mode == SND_PCM_STREAM_PLAYBACK && flags == SND_PCM_NONBLOCK);
    if (hw.openResult) return hw.openResult;
    *pcm = &hw;
    ++hw.opened;
    return 0;
}
static int snd_pcm_set_params(Fake *p, int format, int access, int channels,
                              int rate, int resample, int latency) {
    assert(format == SND_PCM_FORMAT_S16_LE && access == SND_PCM_ACCESS_RW_INTERLEAVED);
    assert(channels == 2 && rate == 48000 && !resample && latency == 60000);
    return p->setup;
}
static long snd_pcm_writei(Fake *p, const int16_t *samples, int count) {
    assert(p->opened == p->closed + 1);
    entered.store(true);
    while (gate.load()) std::this_thread::yield();
    if (p->stuck) return -EAGAIN;
    int n = take(p->writes, count);
    assert(n <= count);
    if (n > 0) p->sent.insert(p->sent.end(), samples, samples + n*2);
    return n;
}
static int snd_pcm_wait(Fake *p, int ms) {
    assert(ms >= 1 && ms <= 5);
    if (p->stuck && !p->spurious) std::this_thread::sleep_for(std::chrono::milliseconds(ms));
    return take(p->waits, 1);
}
static void snd_pcm_drop(Fake *) {}
static int snd_pcm_delay(Fake *, long *v) {*v=0;return 0;}
static int snd_pcm_state(Fake *p) {return take(p->states, p->state);}
static int snd_pcm_drain(Fake *p) {++p->drained;return take(p->drains, 0);}
static int snd_pcm_prepare(Fake *p) {++p->prepared;return p->recover;}
static void snd_pcm_close(Fake *p) {++p->closed;}

#include "pcm_queue.hpp"

using Stereo = std::array<int16_t, 1920>;
static Stereo sample(int id) {
    Stereo a{};
    for (int i = 0; i < 1920; ++i) a[i] = static_cast<int16_t>(id*2 + i - 960);
    return a;
}
static void push(PcmQueue &q, int id) {
    auto a = sample(id);
    q.push(a.data(), id, 20000ULL*id, 123);
    a.fill(-8888);
}
template<class Pred>
static void until(Pred ready) {
    auto limit = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (!ready()) {
        assert(std::chrono::steady_clock::now() < limit);
        std::this_thread::yield();
    }
}
int main() {
    {
        PcmQueue q;
        hw.writes = {1, 479, -EAGAIN, 0, -EINTR, 1, 200, 15};
        hw.waits = {-EINTR, 1};
        hw.drains = {-EAGAIN, -EINTR};
        push(q, 1);
        q.finish(true);
        auto expected = sample(1);
        assert(std::equal(hw.sent.begin(), hw.sent.end(), expected.begin(), expected.end()));
        assert(q.submitted == 1 && q.shorts == 5 && q.waits == 2 && q.errors == 0);
        assert(hw.drained == 3 && !q.drainErrors && hw.closed == 1);
        std::puts("PASS short writes, EINTR, EAGAIN, partial progress and bounded drain retries");
    }
    {
        hw = Fake{};
        PcmQueue q;
        hw.writes = {240, -EPIPE, 120, -EAGAIN};
        hw.waits = {-EPIPE};
        push(q, 2);
        q.finish(true);
        auto expected = sample(2);
        assert(std::equal(hw.sent.begin(), hw.sent.end(), expected.begin(), expected.end()));
        assert(q.xruns == 2 && hw.prepared == 2 && q.submitted == 1 && !q.errors);
        std::puts("PASS XRUN recovery after both write and wait");
    }
    {
        hw = Fake{};
        PcmQueue q;
        hw.writes = {480, -EPIPE};
        hw.recover = -EIO;
        push(q, 3);
        q.finish(true);
        assert(q.lost == 480 && q.errors == 1 && !q.submitted && hw.closed == 1);
        std::puts("PASS count only the unwritten tail after unrecoverable XRUN");
    }
    {
        hw = Fake{};
        hw.stuck = true;
        PcmQueue q;
        push(q, 4);
        q.finish(true);
        assert(q.timeouts == 1 && q.errors == 1 && q.lost == 960);
        hw.spurious = true;
        push(q, 5);
        q.finish(true);
        assert(q.timeouts == 2 && q.errors == 2 && q.lost == 1920);
        assert(hw.opened == 2 && hw.closed == 2);
        std::puts("PASS bounded busy and spurious-ready waits");
    }
    {
        hw = Fake{};
        PcmQueue q;
        entered.store(false);
        gate.store(true);
        push(q, 1);
        until([]{return entered.load();});
        for (int i=2; i<=7; ++i) push(q,i);
        assert(q.peak == 6 && !q.overflows && !q.lost);
        push(q,8);
        push(q,9);
        assert(q.peak == 6 && q.overflows == 2 && q.lost == 1920);
        gate.store(false);
        q.finish(true);
        std::vector<int16_t> wanted;
        for (int id: {1,4,5,6,7,8,9}) {
            auto a = sample(id);
            wanted.insert(wanted.end(), a.begin(), a.end());
        }
        assert(hw.sent == wanted && q.submitted == 7 && q.errors == 2);
        std::puts("PASS nonblocking overload keeps only the six newest queued packets");
    }
    {
        hw = Fake{};
        PcmQueue q;
        push(q, 20);
        until([&]{return q.submitted == 1;});
        q.finish(false);
        assert(hw.drained == 0 && hw.closed == 1);
        hw.drains = {-EIO};
        push(q, 21);
        q.finish(true);
        assert(hw.opened == 2 && hw.closed == 2 && q.drainErrors == 1);
        q.finish(true);
        std::puts("PASS cancellation, reopen and drain error accounting");
    }
    {
        hw = Fake{};
        PcmQueue q;
        assert(snd_pcm_state(&hw) == SND_PCM_STATE_RUNNING);
        hw.states = {SND_PCM_STATE_SETUP};
        hw.drains = {-EAGAIN, -EIO};
        push(q, 22);
        q.finish(true);
        assert(hw.drained == 1 && hw.closed == 1 && !q.drainErrors);
        hw.states = {SND_PCM_STATE_RUNNING, SND_PCM_STATE_SETUP};
        hw.drains = {-EAGAIN, -EIO};
        push(q, 23);
        q.finish(true);
        assert(hw.drained == 2 && hw.closed == 2 && !q.drainErrors);
        std::puts("PASS completed drain stops at SETUP before and after retry delay");
    }
    {
        hw = Fake{};
        PcmQueue q;
        hw.openResult = -EIO;
        push(q,1);
        q.finish(true);
        assert(!hw.opened && !hw.closed && q.errors == 1);
        hw.openResult = 0;
        hw.setup = -EIO;
        push(q,2);
        q.finish(true);
        assert(hw.opened == 1 && hw.closed == 1 && q.errors == 2 && q.lost == 1920);
        std::puts("PASS unavailable sound card and setup error");
    }
    {
        hw = Fake{};
        PcmQueue q;
        std::vector<int16_t> expected;
        for (unsigned i=0; i<100; ++i) {
            auto a = sample(i);
            expected.insert(expected.end(), a.begin(), a.end());
            push(q, i);
            until([&]{return q.submitted == i+1;});
        }
        q.finish(true);
        assert(hw.sent == expected && !q.errors && !q.lost && hw.opened == 1);
        std::puts("PASS all 96,000 stereo frames match, including tail");
    }
}
