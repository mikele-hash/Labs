#include "contract.h"
extern "C" int prime_count(int a, int b) {
    int cnt = 0;
    for (int n = a; n <= b; ++n) {
        if (n < 2) continue;
        bool prime = true;
        for (int d = 2; d < n; ++d)
            if (n % d == 0) { prime = false; break; }
        if (prime) ++cnt;
    }
    return cnt;
}

extern "C" float pi(int k) {
    double s = 0;
    for (int i = 0; i < k; ++i) {
        double term = 1.0 / (2 * i + 1);
        s += (i % 2 == 0) ? term : -term;
    }
    return (float)(4 * s);
}
