#include "resources.hpp"

#include <cstring>
#include <stdexcept>
#include <string>

namespace graphics {
using internal::context;

void check(VkResult result, const char* operation) {
    if (result != VK_SUCCESS) {
        throw std::runtime_error(std::string(operation) + " failed (VkResult " + std::to_string(result) + ")");
    }
}

void createBuffer(Buffer& buffer, VkDeviceSize size, VkBufferUsageFlags usage, bool host) {
    VkBufferCreateInfo info{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};
    info.size = size;
    info.usage = usage;
    VmaAllocationCreateInfo memory{};
    memory.usage = host ? VMA_MEMORY_USAGE_AUTO : VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    memory.flags = host ? (VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT |
                           VMA_ALLOCATION_CREATE_MAPPED_BIT) : 0;
    if (!host) memory.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    VmaAllocationInfo allocated{};
    check(vmaCreateBuffer(context.allocator, &info, &memory, &buffer.handle,
                          &buffer.allocation, &allocated), "vmaCreateBuffer");
    buffer.mapped = allocated.pMappedData;
}

void writeBuffer(const Buffer& buffer, const void* data, size_t size, VkDeviceSize offset) {
    std::memcpy(static_cast<char*>(buffer.mapped) + offset, data, size);
    check(vmaFlushAllocation(context.allocator, buffer.allocation, offset, size), "vmaFlushAllocation");
}

void uploadGeometry(Buffer& buffer, const void* data, size_t size, VkBufferUsageFlags usage) {
    Buffer staging{};
    try {
        createBuffer(staging, size, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, true);
        writeBuffer(staging, data, size);
        createBuffer(buffer, size, usage | VK_BUFFER_USAGE_TRANSFER_DST_BIT, false);
        immediateSubmit([&](VkCommandBuffer cmd) {
            VkBufferCopy copy{0, 0, size};
            vkCmdCopyBuffer(cmd, staging.handle, buffer.handle, 1, &copy);
            VkBufferMemoryBarrier barrier{VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER};
            barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
            barrier.dstAccessMask = (usage == VK_BUFFER_USAGE_VERTEX_BUFFER_BIT)
                ? VK_ACCESS_VERTEX_ATTRIBUTE_READ_BIT : VK_ACCESS_INDEX_READ_BIT;
            barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.buffer = buffer.handle;
            barrier.size = VK_WHOLE_SIZE;
            vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_VERTEX_INPUT_BIT,
                                 0, 0, nullptr, 1, &barrier, 0, nullptr);
        });
    } catch (...) {
        destroy(staging);
        throw;
    }
    destroy(staging);
}

void destroy(Buffer& buffer) {
    if (buffer.handle) vmaDestroyBuffer(context.allocator, buffer.handle, buffer.allocation);
    buffer = {};
}

void createImage(Image& image, VkExtent2D extent, VkFormat format, VkImageUsageFlags usage,
                 VkImageAspectFlags aspect) {
    VkImageCreateInfo info{VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO};
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = format;
    info.extent = {extent.width, extent.height, 1};
    info.mipLevels = info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = usage;
    VmaAllocationCreateInfo memory{};
    memory.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
    memory.requiredFlags = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    check(vmaCreateImage(context.allocator, &info, &memory, &image.handle,
                         &image.allocation, nullptr), "vmaCreateImage");

    VkImageViewCreateInfo view{VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO};
    view.image = image.handle;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = format;
    view.subresourceRange = {aspect, 0, 1, 0, 1};
    check(vkCreateImageView(context.device, &view, nullptr, &image.view), "vkCreateImageView");
}

void destroy(Image& image) {
    if (image.sampler) vkDestroySampler(context.device, image.sampler, nullptr);
    if (image.view) vkDestroyImageView(context.device, image.view, nullptr);
    if (image.handle) vmaDestroyImage(context.allocator, image.handle, image.allocation);
    image = {};
}

void immediateSubmit(const std::function<void(VkCommandBuffer)>& record) {
    VkCommandPoolCreateInfo info{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};
    info.flags = VK_COMMAND_POOL_CREATE_TRANSIENT_BIT;
    info.queueFamilyIndex = context.graphics_queue_index;
    VkCommandPool pool{};
    check(vkCreateCommandPool(context.device, &info, nullptr, &pool), "vkCreateCommandPool");
    try {
        VkCommandBufferAllocateInfo allocate{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};
        allocate.commandPool = pool;
        allocate.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocate.commandBufferCount = 1;
        VkCommandBuffer cmd{};
        check(vkAllocateCommandBuffers(context.device, &allocate, &cmd), "vkAllocateCommandBuffers");
        VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
        begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        check(vkBeginCommandBuffer(cmd, &begin), "vkBeginCommandBuffer");
        record(cmd);
        check(vkEndCommandBuffer(cmd), "vkEndCommandBuffer");
        VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};
        submit.commandBufferCount = 1;
        submit.pCommandBuffers = &cmd;
        check(vkQueueSubmit(context.graphics_queue, 1, &submit, VK_NULL_HANDLE), "vkQueueSubmit");
        check(vkQueueWaitIdle(context.graphics_queue), "vkQueueWaitIdle");
    } catch (...) {
        vkDestroyCommandPool(context.device, pool, nullptr);
        throw;
    }
    vkDestroyCommandPool(context.device, pool, nullptr);
}

void transition(VkCommandBuffer cmd, VkImage image, VkImageAspectFlags aspect,
                VkImageLayout oldLayout, VkImageLayout newLayout,
                VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage,
                VkAccessFlags srcAccess, VkAccessFlags dstAccess) {
    VkImageMemoryBarrier barrier{VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER};
    barrier.srcAccessMask = srcAccess;
    barrier.dstAccessMask = dstAccess;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange = {aspect, 0, 1, 0, 1};
    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

void setViewport(VkCommandBuffer cmd, VkExtent2D extent) {
    VkViewport viewport{0, 0, float(extent.width), float(extent.height), 0, 1};
    VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);
}

}
