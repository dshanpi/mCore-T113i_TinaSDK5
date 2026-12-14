// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <string>
#include <system_error>
#include <sys/stat.h>
#include <unistd.h>
namespace tinyfs {
struct path {
    std::string s;
    path(const std::string& v):s(v){}
    const std::string& string() const {return s;}
    operator const char*() const {return s.c_str();}
    path operator/(const char *child) const {return path(s+"/"+child);}
};
enum perms {owner_read=0400,owner_write=0200};
enum class perm_options {replace};
inline bool exists(const path &p){return access(p,F_OK)==0;}
inline void permissions(const path &p,int mode,perm_options,std::error_code &ec){
    if(chmod(p,mode)) ec={errno,std::generic_category()};
}
inline void create_directories(const path &p,std::error_code &ec){
    if(mkdir(p,0700)&&errno!=EEXIST) ec={errno,std::generic_category()};
}
}
