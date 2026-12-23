#pragma once

#include "graphics_internal.hpp"
#include <vulkan/vulkan.h>
#include <functional>

namespace graphics {

struct Buffer {
    VkBuffer handle{};
    VmaAllocation allocation{};
    void* mapped{};
};

struct Image {
    VkImage handle{};
    VmaAllocation allocation{};
    VkImageView view{};
    VkSampler sampler{};
};

void check(VkResult result, const char* operation);
void createBuffer(Buffer& buffer, VkDeviceSize size, VkBufferUsageFlags usage, bool host);
void writeBuffer(const Buffer& buffer, const void* data, size_t size, VkDeviceSize offset = 0);
void uploadGeometry(Buffer& buffer, const void* data, size_t size, VkBufferUsageFlags usage);
void destroy(Buffer& buffer);
void createImage(Image& image, VkExtent2D extent, VkFormat format, VkImageUsageFlags usage,
                 VkImageAspectFlags aspect);
void destroy(Image& image);
void immediateSubmit(const std::function<void(VkCommandBuffer)>& record);
void transition(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect,
                VkImageLayout oldLayout, VkImageLayout newLayout,
                VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage,
                VkAccessFlags srcAccess, VkAccessFlags dstAccess);
void setViewport(VkCommandBuffer cmd, VkExtent2D extent);

}
