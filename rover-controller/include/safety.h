#pragma once

#include <cstddef>

// Preflight checks that decide whether the rover's Wi-Fi access point is safe to start.
// Nothing here touches Arduino headers, so the rules can be compiled and tested on a
// normal machine: see tests/safety_test.cpp.

namespace rover {

// The sketch ships with this placeholder in include/config.h.
constexpr const char* kPlaceholderApPassword = "YOUR_AP_PASSWORD";

// WiFi.softAP() refuses anything shorter than 8 characters, and the AP simply does not
// come up, which looks like a dead board.
constexpr std::size_t kMinApPasswordLength = 8;

enum class ApPasswordStatus {
    ok,
    placeholder,  // still the shipped default: anyone in range can join and drive
    too_short,    // under 8 characters: the access point never starts
};

inline std::size_t textLength(const char* text) {
    if (text == nullptr) return 0;
    std::size_t length = 0;
    while (text[length] != '\0') ++length;
    return length;
}

inline bool sameText(const char* a, const char* b) {
    const std::size_t lengthA = textLength(a);
    if (lengthA != textLength(b)) return false;
    for (std::size_t i = 0; i < lengthA; ++i) {
        if (a[i] != b[i]) return false;
    }
    return true;
}

inline ApPasswordStatus checkApPassword(const char* password) {
    if (textLength(password) < kMinApPasswordLength) return ApPasswordStatus::too_short;
    if (sameText(password, kPlaceholderApPassword)) return ApPasswordStatus::placeholder;
    return ApPasswordStatus::ok;
}

inline const char* apPasswordStatusText(ApPasswordStatus status) {
    switch (status) {
        case ApPasswordStatus::placeholder:
            return "AP password is still the shipped default";
        case ApPasswordStatus::too_short:
            return "AP password is shorter than 8 characters";
        case ApPasswordStatus::ok:
            break;
    }
    return "AP password looks usable";
}

}  // namespace rover
