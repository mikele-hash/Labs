#include <string>
#include <vector>
#include <unistd.h>
#include <dlfcn.h>
#include "contract.h"

typedef int   (*prime_fn)(int, int);
typedef float (*pi_fn)(int);

static void out_line(const std::string& s) {
    write(STDOUT_FILENO, s.data(), s.size());
    write(STDOUT_FILENO, "\n", 1);
}
static std::string read_line() {
    std::string l; char c;
    while (read(STDIN_FILENO, &c, 1) == 1) { if (c == '\n') break; l += c; }
    return l;
}
static std::vector<std::string> split(const std::string& s) {
    std::vector<std::string> t; std::string cur;
    for (char c : s) {
        if (c == ' ' || c == '\t') { if (!cur.empty()) { t.push_back(cur); cur.clear(); } }
        else cur += c;
    }
    if (!cur.empty()) t.push_back(cur);
    return t;
}

int main() {
    int current = 1;
    void* handle = dlopen("./libimpl1.so", RTLD_NOW);
    if (!handle) { out_line(dlerror()); return 1; }
    prime_fn pc = (prime_fn)dlsym(handle, "prime_count");
    pi_fn    pf = (pi_fn)dlsym(handle, "pi");
    if (!pc || !pf) { out_line("dlsym failed"); return 1; }

    out_line("Программа 2 (dlopen). Команды: 0 | 1 a b | 2 k. Текущая реализация: 1");
    while (true) {
        write(STDOUT_FILENO, "> ", 2);
        std::string line = read_line();
        if (line.empty()) break;
        auto t = split(line);
        if (t.empty()) continue;

        if (t[0] == "0") {
            dlclose(handle);
            current = (current == 1) ? 2 : 1;
            std::string path = (current == 1) ? "./libimpl1.so" : "./libimpl2.so";
            handle = dlopen(path.c_str(), RTLD_NOW);
            if (!handle) { out_line(dlerror()); return 1; }
            pc = (prime_fn)dlsym(handle, "prime_count");
            pf = (pi_fn)dlsym(handle, "pi");
            out_line("Переключено на реализацию " + std::to_string(current));
        } else if (t[0] == "1" && t.size() >= 3) {
            int a = std::stoi(t[1]), b = std::stoi(t[2]);
            out_line("prime_count = " + std::to_string(pc(a, b)));
        } else if (t[0] == "2" && t.size() >= 2) {
            out_line("pi = " + std::to_string(pf(std::stoi(t[1]))));
        } else out_line("Неизвестная команда");
    }
    dlclose(handle);
    return 0;
}
