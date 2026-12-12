#include <string>
#include <vector>
#include <unistd.h>
#include "contract.h"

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
    out_line("Программа 1 (линковка при компиляции, реализация 1). Команды: 1 a b | 2 k");
    while (true) {
        write(STDOUT_FILENO, "> ", 2);
        std::string line = read_line();
        if (line.empty()) break;
        auto t = split(line);
        if (t.empty()) continue;

        if (t[0] == "1" && t.size() >= 3) {
            int a = std::stoi(t[1]), b = std::stoi(t[2]);
            out_line("prime_count = " + std::to_string(prime_count(a, b)));
        } else if (t[0] == "2" && t.size() >= 2) {
            out_line("pi = " + std::to_string(pi(std::stoi(t[1]))));
        } else if (t[0] == "0") {
            out_line("Переключение недоступно в программе 1");
        } else out_line("Неизвестная команда");
    }
    return 0;
}
