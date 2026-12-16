// Local diagnostic for D320 R4, using the production framebuffer and video output.
#include "projection-output.h"
#include <chrono>
#include <thread>
#include <fstream>
#include <iterator>
int main() {
    std::ifstream src("/tmp/r4test.h264", std::ios::binary);
    std::vector<uint8_t> buf((std::istreambuf_iterator<char>(src)), {});
    if(buf.empty()||buf.size()>1048576) return 1;
    std::vector<size_t> ix;
    for(size_t i=0;i+4<buf.size();i++)
        if(!buf[i]&&!buf[i+1]&&!buf[i+2]&&buf[i+3]==1&&(buf[i+4]&31)==9)ix.push_back(i);
    if(ix.size()!=180||ix[0])return 2;
    ix.push_back(buf.size());
    using Clock=std::chrono::steady_clock;
    const auto begin=Clock::now();
    unsigned frames=0;
    {
        Output out;
        for(int j=0;j<3;j++)
        for(size_t k=0;k+1<ix.size();++k){
            out.video(buf.data()+ix[k],ix[k+1]-ix[k]);
            out.finishUnit();
            if(++frames%60==0)fprintf(stderr,"AU_SENT=%u\n",frames);
            std::this_thread::sleep_until(begin+std::chrono::microseconds(frames*1000000LL/30));
        }
    }
    fprintf(stderr,"DONE %u ELAPSED_MS=%lld\n",frames,(long long)std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now()-begin).count());
}
