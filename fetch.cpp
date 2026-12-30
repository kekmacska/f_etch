#include <initializer_list>
#include <string>
#include <string_view>
#include "platforms/shared.cpp"

using namespace std;

#if defined(__linux__) && !defined(__ANDROID__)
    #define IS_NON_ANDROID_LINUX 1
#endif

#ifdef IS_NON_ANDROID_LINUX
    #include <print>
    #include "platforms/linux.cpp"
    #include "ascii/linux.hpp"
    #include "ascii/arch.hpp"
    #include "ascii/debian.hpp"
#endif

#ifdef __ANDROID__
    #include <iostream>
    #include "platforms/android.cpp"
    #include "ascii/android.hpp"
#endif

struct LogoRule {
    const initializer_list<string_view> distros;
    const string_view logo;
};

// customize the return values. see definitions in ascii/*.hpp
const string_view logo_for_distro() {
#ifdef IS_NON_ANDROID_LINUX
    static const LogoRule LOGO_RULES[] = {
        {{"Arch"}, archlogo_fullblock},
        {{"Debian", "Ubuntu", "Mint", "Pop"}, debianlogo_swirl},
        /*
        {{"Fedora", "Red Hat", "CentOS", "Rocky", "Alma"}, redhat_logo},
        {{"SUSE"}, suse_logo},
        {{"Gentoo"}, gentoo_logo},
        */
    };
    const auto& family = distro_family();
    const auto& name = distro();

    for (const auto& rule : LOGO_RULES) {
        for(const auto& pattern : rule.distros) {
            if(family.find(pattern)!=string::npos || name.find(pattern)!=string::npos) {
                return rule.logo;
            }
        }
    }

    // generic linux mascot
    return linuxlogo_tux_official;
#endif

// customize these as you wish. empty string is terminal default, usually white
#define DISTRO_FAMILY_COLOR "\x1b[38;2;0;215;255m"   // cyan
#define DISTRO_COLOR        "\x1b[38;2;255;95;175m"  // pink
#define CPU_COLOR           "\x1b[38;2;255;175;0m"   // amber
#define KERNEL_COLOR        "\x1b[38;2;175;95;255m"  // purple
#define UPTIME_COLOR        "\x1b[38;2;0;255;127m"  // Spring Green
#define GPU_COLOR           "\x1b[38;2;80;145;255m"  // Electric Blue
#define RAM_COLOR           "\x1b[38;2;0;175;160m"  // Teal
#define RAM_PERCENT_COLOR   "\x1b[38;2;144;238;144m" // Light Green
#define RESET "\x1b[0m"

#ifdef __ANDROID__
    return androidlogo_dot;
#endif
    return "";
}


static const string cpu() {
    #ifdef __ANDROID__
        return android_cpu();
    #endif

    #ifdef IS_NON_ANDROID_LINUX
        return linux_cpu();
    #endif
    // else
    return "unknown";
}

static const string gpu() {
    #ifdef __ANDROID__
        return android_gpu();
    #endif

    #ifdef IS_NON_ANDROID_LINUX
        return linux_gpu();
    #endif
    // else
    return "unknown";
}

static const string ram() {
    #ifdef __ANDROID__
        return memusage(RAM_PERCENT_COLOR, RAM_COLOR);
    #endif

    #ifdef IS_NON_ANDROID_LINUX
        return linux_ram()+' '+memusage(RAM_PERCENT_COLOR,RAM_COLOR);
    #endif
    //else
    return "unknown";
}

int main() {
    #ifdef __ANDROID__
        ios_base::sync_with_stdio(false);
        cin.tie(nullptr);

        // print on android doesn't work with -march=native
        cout << logo_for_distro() << "\n"
            << DISTRO_FAMILY_COLOR << distro_family() << RESET << "\n"
            << DISTRO_COLOR << distro() << RESET << "\n"
            << CPU_COLOR << cpu() << RESET << "\n"
            << KERNEL_COLOR << kernelver() << RESET << "\n"
            << UPTIME_COLOR << uptime() << RESET << "\n"
            << GPU_COLOR << gpu() << RESET << "\n"
            << RAM_COLOR << ram() << RESET << "\n";
    #endif

    #ifdef IS_NON_ANDROID_LINUX
        print(
            "{}{}\n" // logo
            "{}{}{}\n" // distro family
            "{}{}{}\n" // distro
            "{}{}{}\n" // cpu
            "{}{}{}\n" // kernelver
            "{}{}{}\n" // uptime
            "{}{}{}\n" // gpu
            "{}{}{}\n", // ram
            logo_for_distro(), RESET,
            DISTRO_FAMILY_COLOR, distro_family(), RESET,
            DISTRO_COLOR, distro(), RESET,
            CPU_COLOR, cpu(), RESET,
            KERNEL_COLOR, kernelver(), RESET,
            UPTIME_COLOR, uptime(), RESET,
            GPU_COLOR, gpu(), RESET,
            RAM_COLOR, ram(), RESET
        );
    #endif

    return 0;
}
