"""Apply the PCM queue to a private, hash-checked R1 source copy."""

from hashlib import sha256
from pathlib import Path
import argparse


BASE = "ad6de736d20611b8f18aa1063e80b3a1ec1841dd7f1af0bb6f000a9696556310"


def adapt(raw):
    if sha256(raw).hexdigest() != BASE:
        raise ValueError("expected unmodified T113i D320 RX R1 app/player.cpp")
    src = raw.decode("utf-8")

    def replace(begin, end, new):
        nonlocal src
        if src.count(begin) != 1:
            raise ValueError("unexpected R1 layout")
        i = src.index(begin)
        j = src.index(end, i + len(begin)) if end else i + len(begin)
        src = src[:i] + new + src[j:]

    replace("using namespace awstreamplayer;", None,
            '#include "pcm_queue.hpp"\nusing namespace awstreamplayer;')
    replace("    snd_pcm_t *pcm=", "    unsigned video=", """    PcmQueue sink;
    unsigned videoUs=0;
""")
    replace(",pcmFrames=0;", None, ";")
    replace("        if(pcm){", "        if(opus)", "        sink.finish(false);\n")
    replace("        if(!pcm){", "    void submit(", """        sink.push(samples,as,apts,videoUs);
    }
""")
    replace("        if(ve)for", None, """        auto begin=Clock::now();
        if(ve)for""")
    replace("        ++video;", None, """        videoUs=unsigned(std::chrono::duration_cast<Micros>(Clock::now()-begin).count());
        // Do not charge the first VE creation / decode to the playback timeline.
        if(!dry && key && pts==start)origin=Clock::now();
        ++video;""")
    replace("    void stats(){", "    void run(int fd)", r'''    void stats(){
        std::fprintf(stderr,"DSAV dry=%d video=%u idr=%u audio_decoded=%u pcm_written=%u"
          " gaps=%u skipped=%u audio_errors=%u pcm_short=%u pcm_waits=%u"
          " pcm_xruns=%u pcm_timeouts=%u pcm_unwritten_frames=%u"
          " pcm_overflows=%u pcm_peak=%u pcm_drain_errors=%u\n",
          dry,video,idrs,audio,sink.submitted.load(),gaps,skip,audioErrors+sink.errors.load(),
          sink.shorts.load(),sink.waits.load(),sink.xruns.load(),sink.timeouts.load(),
          sink.lost.load(),sink.overflows.load(),sink.peak.load(),sink.drainErrors.load());
    }
''')
    replace("        stats();\n        if(dry)", None,
            "        sink.finish(!done);\n        stats();\n        if(dry)")
    return src.encode("utf-8")


if __name__ == "__main__":
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("r1", type=Path)
    p.add_argument("output", type=Path)
    args = p.parse_args()
    result = adapt(args.r1.read_bytes())
    with args.output.open("xb") as target:
        target.write(result)
