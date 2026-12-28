#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace wuhu::net {

inline constexpr uint32_t kProtocolVersion = 1;
inline constexpr std::size_t kRoomCodeLength = 6;

// 32 symbols: A-Z without I and O, plus 2-9. Uppercase only.
inline constexpr char kRoomCodeAlphabet[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";

std::string EncodeRoomCode(uint32_t value);
bool DecodeRoomCode(std::string_view code, uint32_t& value);

}  // namespace wuhu::net
