#include <cerrno>
#include <charconv>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <array>
#include <fcntl.h>
#include <string>
#include <string_view>
#include <sys/utsname.h>
#include <sys/sysinfo.h>
#include <system_error>
#include <unistd.h>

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

string memusage(string_view percent_color={}, string_view restore_color={}) {
    // memory usage and capacity
    const int memfd=open("/proc/meminfo",O_RDONLY|O_CLOEXEC);
    if(memfd<0) { return "unknown"; }

    array<char,4096> buf;
    ssize_t n;
    do {
        n=read(memfd,buf.data(),buf.size());
    } while(n<0&&errno==EINTR);
    close(memfd);
    if(n<=0) { return "unknown"; }
    
    const string_view sv(buf.data(),static_cast<size_t>(n));
    uint_fast64_t mem_total=0; uint_fast64_t mem_available=0;
    bool have_total=false; bool have_available=false;

    size_t pos_total=sv.find("MemTotal");
    if(pos_total!=string_view::npos) {
        const char* num_start=sv.data()+pos_total+9;
        const char* num_end=sv.data()+n;

        while(num_start<num_end&&(*num_start==0x20||*num_start=='\t')) { ++num_start; }

        auto [ptr,ec]=
            from_chars(num_start,num_end,mem_total);
        
        if(ec==errc{}) { have_total=true; }
    }

    size_t pos_avail=sv.find("MemAvailable");
    if(pos_avail!=string_view::npos) {
        const char* num_start=sv.data()+pos_avail+13;
        const char* num_end=sv.data()+n;

        while(num_start<num_end&&(*num_start==0x20||*num_start=='\t')) { num_start++; }

        auto [ptr,ec]=
            from_chars(num_start,num_end,mem_available);
        
        if(ec==errc{}) { have_available=true; }
    }

    if(!have_total||!have_available||mem_total==0||mem_available>mem_total) { return "unknown"; }

    const uint_fast64_t used=mem_total-mem_available;
    const uint_fast64_t used_hundredths=(used*100ULL+524288ULL)/1048576ULL;
    const uint_fast64_t total_gib=(mem_total+524288ULL)/1048576ULL;
    const unsigned percent=static_cast<unsigned>((used*100ULL)/mem_total);

    string result;
    result.reserve(80+percent_color.size()+restore_color.size());

    result.push_back(0x20);

    array<char,16> num_buf;

    // Used memory.
    auto [end_used,ec_used]=
        to_chars(num_buf.data(),num_buf.data()+num_buf.size(),used_hundredths/100);

    if(ec_used!=errc{}) { return "unknown"; }

    result.append(num_buf.data(),end_used-num_buf.data());
    result.push_back(0x2E);

    const uint_fast64_t frac=used_hundredths%100;

    if(frac<10) { result.push_back(0x30); }

    auto [end_frac,ec_frac]=
        to_chars(num_buf.data(),num_buf.data()+num_buf.size(),frac);

    if(ec_frac!=errc{}) { return "unknown"; }

    result.append(num_buf.data(),end_frac-num_buf.data());

    result+=" GiB / ";

    // Total memory.
    auto [end_total,ec_total]=
        to_chars(num_buf.data(),num_buf.data()+num_buf.size(),total_gib);

    if(ec_total!=errc{}) { return "unknown"; }

    result.append(num_buf.data(),end_total-num_buf.data());
    result+=" GiB (";

    // Percentage.
    result+=percent_color;

    auto [end_pct,ec_pct]=
        to_chars(num_buf.data(),num_buf.data()+num_buf.size(),percent);

    if(ec_pct!=errc{}) { return "unknown"; }

    result.append(num_buf.data(),end_pct-num_buf.data());
    result.push_back(0x25);

    result+=restore_color;
    result.push_back(0x29);

    return result;
}