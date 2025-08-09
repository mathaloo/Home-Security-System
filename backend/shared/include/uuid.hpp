#include <cctype>
#include <cstdlib>
#include <limits>
#include <cstdint>
#include <cstdio>
#include <climits>
#include <random>
#include <string_view>
#include <unistd.h>
#include <sys/utsname.h>
#include <ctime>

#pragma once

class Uuid {
    inline static size_t _string_len = 37;
    inline static auto _rand_generator = std::mt19937(std::random_device()());
    inline static auto _rand_distr = std::uniform_int_distribution<uint16_t>(
        std::numeric_limits<uint16_t>::min(),
        std::numeric_limits<uint16_t>::max()
    );

    static inline std::string machine_name() {
        char buffer[HOST_NAME_MAX + 1];
        return gethostname(buffer, HOST_NAME_MAX + 1) ? "null" : buffer;
    }

    static inline void machine_cpuid(uint32_t* p, uint32_t ax) {
        __asm__ __volatile__(
            "movl %%ebx, %%esi\n\t"               
            "cpuid\n\t"          
            "xchgl %%ebx, %%esi" 
            : "=a" (p[0]), "=S" (p[1]),
              "=c" (p[2]), "=d" (p[3])            
            : "0" (ax)
        );
    }

public:

    uint16_t ui16[8]; 

    inline std::string str() const {
        std::string str;
        str.resize(_string_len);

        sprintf(
            str.data(),
            "%04hx%04hx-%04hx-%04hx-%04hx-%04hx%04hx%04hx",
            ui16[0], ui16[1], ui16[2], ui16[3],
            ui16[4], ui16[5], ui16[6], ui16[7]
        );

        return str;
    }

    static inline Uuid random(uint32_t seed = time(nullptr)) {
        srand(seed);

        Uuid uuid = { 0 };

        for (size_t i = 0; i != 8; i++) {
            uuid.ui16[i] = (rand() & 0xFFFF);
        }

        uint8_t* version = reinterpret_cast<uint8_t*>(uuid.ui16) + 6;
        uint8_t* variant = reinterpret_cast<uint8_t*>(uuid.ui16) + 8;

        *version &= 0x0f;
        *version |= 0x04;

        *variant &= 0x3f;
        *variant |= 0x80;

        return uuid;
    }

    static inline bool parse(
        const std::string_view str,
        Uuid& uuid
    ) {
        if (str.length() != _string_len) {
            return false;
        }

        int sections = sscanf(
            str.data(), 
            "%04hx%04hx-%04hx-%04hx-%04hx-%04hx%04hx%04hx",
            &uuid.ui16[0], &uuid.ui16[1], &uuid.ui16[2], &uuid.ui16[3],
            &uuid.ui16[4], &uuid.ui16[5], &uuid.ui16[6], &uuid.ui16[7]
        );

        return sections == 8;
    }

    static inline Uuid machine() {
        uint32_t cpuid[4] = { 0, 0, 0, 0 };
        std::string name = machine_name();
        
        machine_cpuid(cpuid, 0);
        uint16_t cpuhash = 0;
        for (uint32_t i = 0; i != 4; i++) {
            cpuhash += (cpuid[i] & 0xFFFF) + (cpuid[i] >> 16);
        }

        uint16_t namehash = 0;
        for (uint32_t i = 0; i != name.size(); i++) {
            namehash += (name[i] << ((i & 1) * 8));
        }

        uint32_t seed = ((uint32_t)cpuhash << 16) | namehash;

        return random(seed);
    }
};
