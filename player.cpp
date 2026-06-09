#ifndef ONLINE_JUDGE
#include "interact.h"
#endif
#include <iostream>
#include <string>

void solve() {   // 全局函数
    int low = 1, high = 100;
    while (true) {
        std::string prompt;
        std::getline(std::cin, prompt);
        int guess = (low + high) / 2;
        std::cout << guess << std::endl;
        std::string response;
        std::cin >> response;
        if (response == "correct") break;
        else if (response == "larger") low = guess + 1;
        else high = guess - 1;
    }
}

int main() {
    #ifdef ONLINE_JUDGE
    interact::init_c();
    #else
    std::ios::sync_with_stdio(false);
    std::cin.tie(0);
    std::cout.tie(0);
    solve();
    #endif
    return 0;
}