#include "pcm_queue.hpp"
#include "jitter.hpp"

using TestClock = std::chrono::steady_clock;
using TestMs = std::chrono::milliseconds;
static void packet(PcmQueue &pcm, int seq, TestClock::time_point due) {
    std::array<int16_t,1920> samples;
    samples.fill(int16_t(seq));
    pcm.push(samples.data(), unsigned(seq), uint64_t(seq)*20000, 300, due);
}
template<class F> static void eventually(F f) {
    auto until=TestClock::now()+TestMs(2000);
    while (!f()) {
        assert(TestClock::now()<until);
        std::this_thread::sleep_for(TestMs(1));
    }
}
int main() {
    {
        PcmQueue pcm;
        const auto due = TestClock::now()+TestMs(120);
        for(int i=0;i<3;++i) packet(pcm, i, due+TestMs(20*i));
        std::this_thread::sleep_for(TestMs(67));
        assert(!pcm.submitted);
        for(int i=3;i<7;++i) packet(pcm, i, due+TestMs(20*i));
        eventually([&]{return pcm.submitted==7;});
        assert(TestClock::now()>=due);
        pcm.finish(true);
        assert(pcm.prefills==1 && !pcm.xruns && !pcm.errors && !pcm.lost);
        assert(hw.sent.size()==7*1920);
        for(unsigned i=0;i<hw.sent.size();++i) assert(hw.sent[i]==int16_t(i/1920));
        std::puts("PASS two 67-ms bursts, 120-ms prefill, exact PCM sample order");
    }
    {
        hw=Fake{};
        hw.states={SND_PCM_STATE_XRUN};
        PcmQueue pcm;
        for(int i=0;i<8;++i) packet(pcm, i, TestClock::now());
        eventually([&]{return pcm.submitted==8;});
        pcm.finish(true);
        assert(pcm.prefills==2 && pcm.xruns==1 && hw.prepared==1 && !pcm.lost);
        std::puts("PASS real underrun state counted, device prepared and primed again");
    }
    {
        hw=Fake{};
        PcmQueue pcm;
        const auto future=TestClock::now()+TestMs(2000);
        packet(pcm,1,future);
        auto begin=TestClock::now();
        eventually([&]{return pcm.submitted==1;});
        assert(TestClock::now()-begin<TestMs(800));
        pcm.finish(true);
        packet(pcm,2,future);
        pcm.finish(false);
        assert(pcm.errors==1 && pcm.lost==960 && pcm.submitted==1);
        std::puts("PASS starvation wait bounded and cancellation reports discarded samples");
    }
    {
        TimedVideo v;
        std::vector<int> frames;
        auto due=TestClock::now()+TestMs(80);
        for(int i=0;i<4;++i) {
            auto t=due+TestMs(i*67);
            assert(v.put(t,[i,t,&frames]{
                assert(TestClock::now()>=t);
                frames.push_back(i);
            }));
        }
        v.finish(true);
        assert((frames==std::vector<int>{0,1,2,3}));
        auto distant=TestClock::now()+TestMs(3000);
        for(int i=0;i<12;++i) assert(v.put(distant,[]{assert(false);}));
        assert(!v.put(distant,[]{assert(false);}));
        v.finish(false);
        assert(v.discarded==12);
        std::puts("PASS 15 fps deadlines, ordered drain and bounded AVC queue cancellation");
    }
}
