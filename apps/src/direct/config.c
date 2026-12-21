#define _GNU_SOURCE
#include "pair.h"
int main(int argc,char **argv)
{
    require(argc==2 && !strcmp(argv[1],"config"),"expected config");
    umask(077);
    pair_read();
    pair_conf();
    return 0;
}
