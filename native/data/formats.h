#pragma once

#include "bytes.h"

#include <optional>
#include <string_view>
#include <vector>

namespace awl::data {

using Buffer = std::vector<std::uint8_t>;

// A result owns one contiguous image, ready for the original unpack routine.
// Unknown resources, such as sound samples, need no conversion.
std::optional<Buffer> convert(Bytes data, std::string_view path);
Buffer convertAgc(Bytes data);
Buffer convertTpl(Bytes data);
Buffer convertGpl(Bytes data);
Buffer convertAct(Bytes data);
Buffer convertAnm(Bytes data);
Buffer convertTam(Bytes data);
Buffer convertCollision(Bytes data);
Buffer convertMapEntries(Bytes data);
Buffer convertSkn(Bytes data);
Buffer convertObjectTree(Bytes data);
Buffer convertRoutes(Bytes data);
Buffer convertScript(Bytes data);
Buffer convertAmbient(Bytes data);
Buffer convertFog(Bytes data);
Buffer convertLightTable(Bytes data);

} // namespace awl::data
