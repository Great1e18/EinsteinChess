#ifndef EINSTEIN_CLI_H
#define EINSTEIN_CLI_H

#include <iosfwd>
#include <random>

namespace einstein {
void runCli(std::istream &input, std::ostream &output, std::mt19937 &rng);
}

#endif
