#ifndef EINSTEIN_CLI_COORDINATES_H
#define EINSTEIN_CLI_COORDINATES_H

#include "core/types.h"

#include <optional>
#include <string>

namespace einstein::cli {

// Terminal coordinates are one-based (column, row).
std::optional<Position> fromXY(int x, int y);
std::string formatPosition(Position pos);

} // namespace einstein::cli

#endif
