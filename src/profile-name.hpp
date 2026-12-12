#pragma once
#include <KoreanText/Text.hpp>

namespace slots {
constexpr size_t nameLimit=20;
constexpr char allowed[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -_.";
inline std::string cleanName(std::string_view text) {
    return korean_text::normalize(text,nameLimit,allowed);
}
inline std::string namePrefix(std::string_view name,size_t count) {
    return korean_text::prefix(name,count);
}
}
