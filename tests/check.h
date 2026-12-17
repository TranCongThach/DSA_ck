// Khung test tối giản: CHECK ghi lỗi và chạy tiếp, finish() trả mã thoát.
#ifndef CHECK_H
#define CHECK_H

#include <iostream>

static int g_checks = 0;
static int g_failures = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        ++g_checks;                                                        \
        if (!(cond)) {                                                     \
            ++g_failures;                                                  \
            std::cout << "  FAIL " << __FILE__ << ":" << __LINE__ << "  "  \
                      << #cond << "\n";                                    \
        }                                                                  \
    } while (0)

inline int finish(const char* name) {
    std::cout << (g_failures == 0 ? "[OK]   " : "[FAIL] ") << name << ": "
              << (g_checks - g_failures) << "/" << g_checks << "\n";
    return g_failures == 0 ? 0 : 1;
}

#endif
