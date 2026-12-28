#include "wuhu/net/codec.h"

#include <cstring>

namespace wuhu::net {

std::string EncodeRoomCode(uint32_t value) {
    std::string code(kRoomCodeLength, kRoomCodeAlphabet[0]);
    for (std::size_t i = 0; i < kRoomCodeLength; ++i) {
        code[i] = kRoomCodeAlphabet[value & 31u];
        value >>= 5;
    }
    return code;
}

bool DecodeRoomCode(std::string_view code, uint32_t& value) {
    if (code.size() != kRoomCodeLength) return false;
    uint32_t result = 0;
    for (std::size_t i = kRoomCodeLength; i-- > 0;) {
        const char symbol = code[i];
        if (symbol == '\0') return false;
        const char* found = std::strchr(kRoomCodeAlphabet, symbol);
        if (found == nullptr) return false;
        result = (result << 5) | static_cast<uint32_t>(found - kRoomCodeAlphabet);
    }
    value = result;
    return true;
}

}  // namespace wuhu::net
