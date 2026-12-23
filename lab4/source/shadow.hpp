#pragma once

#include "resources.hpp"

namespace shadow {

struct Map {
    static constexpr VkExtent2D extent{2048, 2048};
    graphics::Image depth;
    VkFormat format{};
    bool initialized{};
};

void create(Map& map);
void begin(Map& map, VkCommandBuffer cmd, float constantBias, float slopeBias);
void end(Map& map, VkCommandBuffer cmd);

}
