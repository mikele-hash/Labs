#include "contract.h"

extern "C" int prime_count(int a, int b) {
    if (b < 2) return 0;
    char* comp = new char[b + 1]();   // 0 = простое
    for (int i = 2; i * i <= b; ++i)
        if (!comp[i])
            for (int j = i * i; j <= b; j += i) comp[j] = 1;
    int cnt = 0;
    for (int n = (a < 2 ? 2 : a); n <= b; ++n)
        if (!comp[n]) ++cnt;
    delete[] comp;
    return cnt;
}

extern "C" float pi(int k) {
    double p = 1;
    for (int i = 1; i <= k; ++i) {
        double t = (2.0 * i) / (2.0 * i - 1) * (2.0 * i) / (2.0 * i + 1);
        p *= t;
    }
    return (float)(2 * p);
}
