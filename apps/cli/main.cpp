#include "cli.h"

#include <iostream>

int main() {
    std::mt19937 rng(std::random_device{}());
    einstein::runCli(std::cin, std::cout, rng);
}
