#include "interact.h"
#include <iostream>

void init_s(std::istream& pin, std::ostream& pout) {
    auto& rin  = interact::rin();
    auto& rout = interact::rout();

    rout << "Enter secret number (1-100): " << std::endl;
    int secret;
    rin >> secret;

    pout << "Guess: " << std::endl;
    while (true) {
        int guess;
        pin >> guess;
        rout<<"player guess "<<guess<<'\n';
        if (guess > secret)       pout << "smaller" << std::endl,rout<<"smaller\n";
        else if (guess < secret)  pout << "larger" << std::endl,rout<<"larger\n";
        else { pout << "correct" << std::endl,rout<<"correct\n"; break; }
    }
}