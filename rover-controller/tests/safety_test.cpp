// Host-side checks for include/safety.h. No Arduino, no board needed:
//   g++ -std=c++17 -Iinclude tests/safety_test.cpp -o /tmp/safety_test && /tmp/safety_test
#include <cstdio>

#include "safety.h"

static int failures = 0;

static void check(const char* name, bool ok, const char* detail = "") {
    if (!ok) ++failures;
    std::printf("%s - %s%s%s\n", ok ? "PASS" : "FAIL", name, *detail ? ": " : "", detail);
}

int main() {
    using rover::ApPasswordStatus;

    check("shipped placeholder is flagged", rover::checkApPassword("YOUR_AP_PASSWORD") == ApPasswordStatus::placeholder);
    check("a longer password that merely starts the same is fine",
          rover::checkApPassword("YOUR_AP_PASSWORD1") == ApPasswordStatus::ok);
    check("7 characters is rejected", rover::checkApPassword("rover12") == ApPasswordStatus::too_short);
    check("exactly 8 characters is accepted", rover::checkApPassword("rover123") == ApPasswordStatus::ok);
    check("empty password is rejected", rover::checkApPassword("") == ApPasswordStatus::too_short);
    check("missing password is rejected", rover::checkApPassword(nullptr) == ApPasswordStatus::too_short);
    check("a real password is accepted", rover::checkApPassword("ARES1-strong-pass") == ApPasswordStatus::ok);
    check("every status has text to log",
          rover::textLength(rover::apPasswordStatusText(ApPasswordStatus::ok)) > 0 &&
          rover::textLength(rover::apPasswordStatusText(ApPasswordStatus::placeholder)) > 0 &&
          rover::textLength(rover::apPasswordStatusText(ApPasswordStatus::too_short)) > 0);

    std::printf("\n%d check(s) failed\n", failures);
    return failures == 0 ? 0 : 1;
}
