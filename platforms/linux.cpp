#include <array>
#include <cstddef>
#include <cstdlib>
#include <string>
#include <string_view>
#include <sys/types.h>
#include <utility>
#include <fstream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>

using namespace std;

const pair<string, string> read_os_release() {
    ifstream file("/etc/os-release");
    string line;
    string family = "Linux";
    string distro = "Linux (generic)";
    bool have_family = false;
    bool have_distro = false;

    while ((!have_family || !have_distro) && getline(file, line)) {
        // ID_LIKE
        if (!have_family && line.compare(0, 8, "ID_LIKE=") == 0) {
            size_t val_start = 8;
            size_t val_len = line.size() - 8;
            
            if (val_len >= 2 && line[8] == '"' && line.back() == '"') {
                val_start = 9;
                val_len -= 2;
            }
            
            if (val_len > 0) {
                family.assign(line,val_start,val_len);
                if (!family.empty()) family[0] &= ~0x20; // make the first char uppercase if family is not empty, by zeroing the 6th bit from backwards in binary ASCII using AND assignment
                // example: 'A'=0x41, 'a'=0x61 - the hexadecimal difference is 0x20 (bit 6) https://en.wikipedia.org/wiki/ASCII#mwBb4
                family += " Linux";
                have_family = true;
            }
        } 
        // PRETTY_NAME
        else if (!have_distro && line.compare(0, 12, "PRETTY_NAME=") == 0) {
            size_t val_start = 12;
            size_t val_len = line.size() - 12;

            if (val_len >= 2 && line[12] == '"' && line.back() == '"') {
                val_start = 13;
                val_len -= 2;
            }

            if (val_len > 0) {
                distro.assign(line,val_start,val_len);
                have_distro = true;
            }
        }
    }

    return {std::move(family), std::move(distro)};
}

static const pair<string, string>& distro_info() { // helper to only call reader function once
    static const auto info=read_os_release();
    return info;
}

const string& distro_family() {
    return distro_info().first;
}

const string& distro() {
    return distro_info().second;
}

string linux_cpu() {
    ifstream cpuinfo("/proc/cpuinfo");
    string line;
    
    while (getline(cpuinfo, line)) {
        // "model name\t: " is 13 chars. 
        if (line.size() > 13 && memcmp(line.data(), "model name", 10) == 0) {
            size_t colon_pos = 10;
            while (colon_pos < line.size() && line[colon_pos] != ':') ++colon_pos;
            
            if (colon_pos < line.size()) {
                size_t start = colon_pos + 1;
                // Skip leading whitespace
                while (start < line.size() && (line[start] == ' ' || line[start] == '\t')) ++start;
                // Find end of string (trim trailing whitespace)
                size_t end = line.size();
                while (end > start && (line[end-1] == ' ' || line[end-1] == '\t' || line[end-1] == '\r')) --end;
                
                return line.substr(start, end - start);
            }
        }
    }
    return "unknown";
}

string linux_gpu() {
    constexpr array<string_view,2> cards = {"card1", "card0"};
    constexpr string_view prefix = "E:ID_MODEL_FROM_DATABASE=";
    constexpr string_view drm_prefix = "/sys/class/drm/";
    constexpr string_view device_suffix = "/device";
    constexpr string_view udev_prefix = "/run/udev/data/+pci:";

    for(const string_view card : cards) {
        string link_path;
        link_path.reserve(drm_prefix.size()+card.size()+device_suffix.size());
        link_path.append(drm_prefix);
        link_path.append(card);
        link_path.append(device_suffix);

        array<char, 256> target_path{};
        const ssize_t read_len=readlink(link_path.c_str(),target_path.data(),target_path.size()-1u);
        if(read_len<=0) { continue; }

        const size_t target_len=static_cast<size_t>(read_len);
        target_path[target_len]='\0';

        string_view target_view(target_path.data(),target_len);
        const size_t last_slash=target_view.rfind('/');
        if(last_slash==string_view::npos) { continue; }

        string_view bdf=target_view.substr(last_slash+1u);

        string udev_path;
        udev_path.reserve(udev_prefix.size()+bdf.size());
        udev_path.append(udev_prefix);
        udev_path.append(bdf);

        const int fd=open(udev_path.c_str(),O_RDONLY);
        if(fd<0) { continue; }

        array<char,8192> buffer{};
        const ssize_t bytes_read = read(fd, buffer.data(), buffer.size() - 1u);
        close(fd);
        
        if(bytes_read<=0) { continue; }

        const size_t content_len=static_cast<size_t>(bytes_read); // for some reason cast is faster here than assigning as ssize_t (maybe implicit casted?)
        string_view content(buffer.data(),content_len);
        size_t pos = content.find(prefix);

        while(pos!=string_view::npos) {
            size_t line_end=content.find('\n', pos);
            if(line_end==string_view::npos) { line_end = content.size(); }

            string_view line=content.substr(pos,line_end-pos);
            const size_t open_bracket=line.rfind('[');
            const size_t close_bracket=line.rfind(']');

            if (open_bracket!=string_view::npos && close_bracket>open_bracket) {
                return string(line.substr(open_bracket+1u,close_bracket-open_bracket-1u));
            }
            pos=content.find(prefix,line_end);
        }
    }
    return "unknown";
}