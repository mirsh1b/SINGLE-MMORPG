#pragma once
#include "ai.hpp"
#include <string>
#include <string_view>
namespace mmo::combat::ai {
// Versioned independent policy snapshot; caller validates membership/life
// against the authoritative World and Battle checkpoints before commit.
std::string encode_brains(const std::map<Ref,Brain>&);
bool decode_brains(std::string_view,std::map<Ref,Brain>&);
}
