#pragma once

#include <cerrno>
#include <charconv>
#include <cstddef>
#include <fcntl.h>
#include <string>
#include <array>
#include <sys/system_properties.h>
#include <android/api-level.h>
#include <cstdint>
#include <string_view>
#include <unistd.h>

using namespace std;

inline constexpr string_view codenames[] = {
  "Base",                "Base11",
  "Cupcake",             "Donut",
  "Eclair",              "Eclair01",
  "EclairMr1",           "Froyo",
  "Gingerbread",         "GingerbreadMr1",
  "Honeycomb",           "HoneycombMr1",
  "HoneycombMr2",        "IceCreamSandwich",
  "IceCreamSandwichMr1", "JellyBean",
  "JellyBeanMr1",        "JellyBeanMr2",
  "Kitkat",              "KitkatWatch",
  "Lollipop",            "LollipopMr1",
  "M",                   "N",
  "NMr1",                "O",
  "OMr1",                "P",
  "Quince Tart",         "Red Velvet Cake",
  "Snow Cone",           "Snow Cone v2",
  "Tiramisu",            "Upside-Down Cake",
  "Vanilla Ice Cream",   "Baklava",
  "Cinnamon Bun"
}; // from Android 1 to 17

string android_codename() {
#if __ANDROID_API__ >= 26
    if (const prop_info* info = __system_property_find("ro.build.version.codename")) {
        string value;
        // see https://stackoverflow.com/questions/26722040/replacement-for-system-property-get-in-android-l-ndk #1
        __system_property_read_callback(
            info,
            [](void* cookie, const char*, const char* value, uint32_t) {
                *static_cast<string*>(cookie) = value;
            },
            &value
        );

        if (!value.empty()) {
            return value;
        }
    }
#endif

    // else if new API doesn"t work
    char value[PROP_VALUE_MAX] = {};
    uint8_t length = __system_property_get("ro.build.version.codename", value);
    return length > 0 ? string(value, length) : "";
}

const string distro_family() {
    return "Android";
}

string distro() {
    const int api = android_get_device_api_level();
    array<char,16> buf;
    const auto ptr=
        to_chars(buf.data(), buf.data()+buf.size(), api).ptr;
    
    string result="Android ";
    result.append(buf.data(), ptr)
            .append(" ")
            .append(codenames[api-1]);

    return result;
}

string android_cpu() {
    char value[PROP_VALUE_MAX];
    const int len = __system_property_get("ro.soc.model", value);
    return len>0 ? string(value, len) : "unknown";
}

string android_gpu() { // should work on Qualcomm idk others, can't test
    constexpr char path[]="/sys/class/kgsl/kgsl-3d0/gpu_model";
    
    const int fd=open(path,O_RDONLY|O_CLOEXEC);
    if(fd<0) { return "unknown"; }

    array<char,128> buf;
    ssize_t n;

    do {
        n=read(fd,buf.data(),buf.size());
    } while(n<0&&errno==EINTR);

    close(fd);
    
    if(n<=0) { return "unknown"; }

    size_t len=static_cast<size_t>(n);
    while(len&&(buf[len-1]=='\n'||buf[len-1]=='\r')) { --len; }

    return len ? string(buf.data(),len) :  "unknown";
}