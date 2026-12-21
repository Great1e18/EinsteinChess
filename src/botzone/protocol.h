#ifndef EINSTEIN_BOTZONE_PROTOCOL_H
#define EINSTEIN_BOTZONE_PROTOCOL_H
#include "core/state.h"
#include <string>
#include <variant>

namespace einstein::botzone {
struct LayoutRequest {
    Color color;
};
using Request = std::variant<LayoutRequest, State>;
std::optional<Request> parseRequest(const std::string &line);
std::string layoutResponse(int code);
std::string moveResponse(Move move);
} // namespace einstein::botzone
#endif
