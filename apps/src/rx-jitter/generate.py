"""Build a private R1 derivative, using q2 without modifying it in place."""
import os
from pathlib import Path
import runpy
import sys

Q2 = Path(os.environ.get("Q2_SRC", Path(__file__).resolve().parents[2] / "rawdata/rxplayer"))


def swap(s, old, new):
    if s.count(old) != 1:
        raise ValueError("unexpected q2 revision: " + old[:72])
    return s.replace(old, new)


def pcm_source():
    s = (Q2 / "pcm_queue.hpp").read_text(encoding="utf8")
    s = swap(s, "capacity = 6; // ceiling for startup bursts, no prefill",
             "capacity = 15; // 300 ms hard ceiling, including rebuffer bursts")
    s = swap(s, "Timer::time_point pushed;", "Timer::time_point pushed, due;")
    s = swap(s, "uint64_t pts, unsigned videoUs) {",
             "uint64_t pts, unsigned videoUs, Timer::time_point due) {")
    s = swap(s, "p.pushed = Timer::now();", "p.pushed = Timer::now(); p.due = due;")
    s = swap(s, "void run() {", """void run() {
        bool prime = true;""")
    s = swap(s, "                p = queue[first];", """                // After a true underrun, count it before re-priming.
                if (pcm && snd_pcm_state(pcm) == SND_PCM_STATE_XRUN) {
                    ++xruns;
                    event(queue[first], "xrun", -EPIPE, 0);
                    if (snd_pcm_prepare(pcm) < 0) closePCM();
                    prime = true;
                }
                if (prime) {
                    ++prefills;
                    p = queue[first];
                    lock.unlock();
                    openPCM(p); // overlap first device setup with packet arrival
                    lock.lock();
                    auto deadline = p.pushed + Ms(140);
                    // Real packets only. A short EOF may drain immediately.
                    changed.wait_until(lock, deadline, [this]{return sealed || count >= 6;});
                    if (cancel.load() || !count) break;
                    changed.wait_until(lock, std::min(deadline,queue[first].due),
                                       [this]{return sealed;});
                    if (cancel.load() || !count) break;
                    prime = false;
                }
                p = queue[first];""")
    s = swap(s, "            writePeriod(p);", """            unsigned before = xruns.load();
            writePeriod(p);
            if (before != xruns.load() || !pcm) prime = true;""")
    s = swap(s, "std::atomic<unsigned> submitted", "std::atomic<unsigned> prefills{0};\n    std::atomic<unsigned> submitted")
    return s


def player_source(raw):
    s = runpy.run_path(str(Q2 / "generate.py"))["adapt"](raw).decode("utf8")
    s = swap(s, '#include "pcm_queue.hpp"', '#include "pcm_queue.hpp"\n#include "jitter.hpp"')
    s = swap(s, "    unsigned videoUs=0;\n    unsigned video=0,audio=0,idrs=0,gaps=0,skip=0,audioErrors=0;",
             """    TimedVideo timed;
    std::atomic<unsigned> videoUs{0},video{0},idrs{0};
    unsigned audio=0,gaps=0,skip=0,audioErrors=0,rebases=0,reported=0;""")
    s = swap(s, "    void dropVideo(){", "    void dropVideo(){\n        timed.finish(false);")
    i = s.index("    void pace(")
    j = s.index("    void play(", i)
    s = s[:i] + """    Clock::time_point due(uint64_t pts) const {
        return origin+Micros(pts-start)+Micros(120000);
    }
    // Only video may adjust the clock. Lead by at most 20 ms for local
    // files and bursts. A live sender normally paces ingress by itself.
    void pace(uint64_t pts,bool sound){
        if(dry || sound || pts<start)return;
        auto now=Clock::now();
        auto offset=Micros(pts-start);
        auto expected=origin+offset;
        if(expected>now+Micros(300000) || expected+Micros(180000)<now){
            origin=now-offset;
            ++rebases;
            return;
        }
        if(expected>now+Micros(20000))std::this_thread::sleep_until(expected-Micros(20000));
    }
""" + s[j:]
    s = swap(s, "sink.push(samples,as,apts,videoUs);",
             "sink.push(samples,as,apts,videoUs.load(),due(apts));")
    s = swap(s, "start=pts;origin=Clock::now()+Micros(15000);", "start=pts;origin=Clock::now();")
    i = s.index("        auto begin=Clock::now();")
    j = s.index("        // Do not charge", i)
    rendering = s[i:j]
    j = s.index("public:", j)
    s = s[:i] + """        if(dry){++video;if(key)++idrs;return;}
        bool ok=timed.put(due(pts), [this,b=std::move(b),nal=std::move(nal),key]() mutable {
""" + rendering + """            if(key)++idrs;
            ++video;
        });
        if(!ok){++skip;dropVideo();dropAudio();}
        unsigned shown=video.load();
        if(shown && (!reported || shown/300>reported/300)){reported=shown;stats();}
    }
""" + s[j:]
    s = swap(s, "dry,video,idrs,audio,", "dry,video.load(),idrs.load(),audio,")
    s = swap(s, 'pcm_drain_errors=%u\\n"', 'pcm_drain_errors=%u pcm_prefills=%u video_rebases=%u video_discarded=%u\\n"')
    s = swap(s, "sink.drainErrors.load());",
             "sink.drainErrors.load(),sink.prefills.load(),rebases,timed.discarded.load());")
    s = swap(s, "        sink.finish(!done);", "        timed.finish(!done);\n        sink.finish(!done);")
    return s


if __name__ == "__main__":
    src, out = map(Path, sys.argv[1:])
    player = player_source(src.read_bytes())
    pcm = pcm_source()
    for name, body in (("player.cpp", player), ("pcm_queue.hpp", pcm)):
        with (out/name).open("x", encoding="utf8", newline="\n") as f:
            f.write(body)
