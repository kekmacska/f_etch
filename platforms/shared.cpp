#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <string_view>
#include <sys/utsname.h>
#include <sys/sysinfo.h>

using namespace std;

string kernelver() {
    struct utsname uname_data;
    if(uname(&uname_data)!=0)return "unknown"; // if it returns with non-zero, it couldn't get the kernel version

    const string_view release(uname_data.release);
    const string_view machine(uname_data.machine);
    const string_view version(uname_data.version);

    string result;
    result.reserve(release.size()+machine.size()+version.size()+2);

    result.append(release);
    result.push_back(' ');
    result.append(machine);
    result.push_back(' ');
    result.append(version);

    return result;
}

string uptime() {
    struct sysinfo sysinfo_data;
    if(sysinfo(&sysinfo_data)!=0)return "unknown";
    uint64_t uptimes = sysinfo_data.uptime;

    constexpr uint32_t divs[4] = {86'400,3'600,60,1};
    constexpr string_view labels[4] = {" days", " hours", " minutes", " seconds"}; 

    string result;
    result.reserve(16); // reserve 16 bytes
    bool hasvalue = false;
    char buffer[24];
    const size_t sizeof_buffer=sizeof(buffer);

    for(size_t i=0;i<4;++i) {
        if(uptimes<divs[i]){ continue; }
        uint64_t value=uptimes/divs[i];
        uptimes%=divs[i];
        if(hasvalue){ result+=", "; }

        auto ptr=to_chars(buffer,buffer+sizeof_buffer,value).ptr;

        result.append(buffer,ptr);
        result.append(labels[i]);

        hasvalue=true;
    }

    return hasvalue?result:"unknown";
}