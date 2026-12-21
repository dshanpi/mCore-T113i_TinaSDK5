"""Opt-in live loss handling. Apply once to generate.py's private player.cpp."""
from pathlib import Path
import sys

from generate import swap


def live(s):
    # ready means VE and the initial media epoch have been established.
    # A broken reference chain only changes needKey, not the audio clock.
    s = swap(s, "    void dropAudio(){", """    bool needKey=true,goodAudio=false;
    unsigned vGaps=0,aGaps=0,restarts=0,plc=0,plcErrors=0;
    unsigned long long missingAudio=0;
    void conceal(unsigned count,uint64_t nextPts){
        // At most three 20 ms PLC periods. Do not synthesize long stalls,
        // fill stale timestamps or count generated samples as received Opus.
        if(!goodAudio || count==0 || count>3 || nextPts<=apts)return;
        uint64_t delta=nextPts-apts;
        if(delta<=count || delta>200000)return;
        for(unsigned k=1;k<=count;++k){
            uint64_t t=apts+delta*k/(count+1);
            if(t<start || t+100000<vpts)continue;
            int16_t samples[960*2];
            if(opus_decode(opus,nullptr,0,samples,960,0)!=960){
                ++plcErrors;++audioErrors;break;
            }
            ++plc;
            if(!dry)sink.push(samples,as+k,t,videoUs.load(),due(t));
        }
    }
    void dropAudio(){""")
    s = swap(s, "        if(!ready && !key){++skip;return;}",
             """        if((!ready || needKey) && !key){++skip;return;}
        bool recovered=ready && needKey && key;
        needKey=false;""")
    s = swap(s, "        if(dry){++video;if(key)++idrs;return;}",
             "        if(dry){++video;if(key)++idrs;if(recovered)++restarts;return;}")
    s = swap(s, "        if(!ok){++skip;dropVideo();dropAudio();}",
             """        if(!ok){
            ++skip;needKey=true;
            // Cancel only queued video. The next SPS/PPS/IDR restores VE.
            timed.finish(false);
        }else if(recovered)++restarts;""")
    s = swap(s, """                if(haveV && (seq!=vs+1 || pts<vpts)){
                    ++gaps;dropVideo();dropAudio();
                }""",
             """                if(haveV){
                    uint32_t step=seq-vs;
                    if(!step || step>=0x80000000u || pts<vpts){++skip;continue;}
                    if(step!=1){++gaps;++vGaps;needKey=true;}
                }""")
    s = swap(s, """                if(haveA && (seq!=as+1 || pts<apts)){++gaps;dropAudio();}
                haveA=true;as=seq;apts=pts;
                if(ready && pts>=start && pts+100000>=vpts && pts<=vpts+100000){
                    pace(pts,true);play(b);
                }else ++skip;""",
             """                // Keep the stale-audio guard, but a frozen last picture
                // must not stop the independent sound track. Bound lookahead
                // against the monotonic clock if no fresh video is available.
                if(!ready || pts<start || pts+100000<vpts ||
                   (!dry && pts>vpts+100000 && due(pts)>Clock::now()+Micros(500000))){
                    ++skip;continue;
                }
                if(haveA){
                    uint32_t step=seq-as;
                    if(!step || step>=0x80000000u || pts<apts){++skip;continue;}
                    if(step!=1){
                        ++gaps;++aGaps;missingAudio+=step-1;
                        conceal(step-1,pts);
                    }
                }
                haveA=true;as=seq;apts=pts;
                unsigned before=audio;
                play(b);
                goodAudio=audio!=before;""")
    s = swap(s, 'video_discarded=%u\\n"', '''video_discarded=%u"
          " video_gaps=%u idr_restarts=%u audio_gaps=%u audio_missing=%llu"
          " opus_plc=%u plc_errors=%u\\n"''')
    s = swap(s, "rebases,timed.discarded.load());",
             "rebases,timed.discarded.load(),\n          vGaps,restarts,aGaps,missingAudio,plc,plcErrors);")
    return s


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: python3 -B live.py /private/build/player.cpp")
    path = Path(sys.argv[1])
    if path.is_symlink() or not path.is_file():
        raise SystemExit("need a generated regular player.cpp")
    raw = path.read_bytes()
    s = live(raw.decode("utf8"))
    path.write_bytes(s.encode("utf8"))
