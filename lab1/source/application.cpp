#include "application.hpp"
#include "graphics.hpp"
#include "sphere.hpp"
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <cstring>

namespace {
using graphics::internal::context;

graphics::Pipeline pipeline;
graphics::Buffer vertices, indices;
graphics::DescriptorSet descriptor;
VkDescriptorPool descriptorPool{};
float cameraDistance = 4.8f;
float fieldOfView = 45.0f;

bool upload(graphics::Buffer& buffer, const void* source, VkDeviceSize size, VkBufferUsageFlags usage) {
    if (!graphics::createBuffer(size, usage, VMA_MEMORY_USAGE_CPU_TO_GPU, buffer)) return false;
    void* mapped = nullptr;
    if (vmaMapMemory(context.allocator, buffer.allocation, &mapped) != VK_SUCCESS) return false;
    std::memcpy(mapped, source, size);
    const auto result = vmaFlushAllocation(context.allocator, buffer.allocation, 0, size);
    vmaUnmapMemory(context.allocator, buffer.allocation);
    return result == VK_SUCCESS;
}
}

namespace application {

bool initialize() {
    std::vector<sphere::Vertex> vertexData;
    std::vector<uint32_t> indexData;
    sphere::generate(vertexData, indexData);
    return upload(vertices, vertexData.data(), vertexData.size() * sizeof(sphere::Vertex),
                  VK_BUFFER_USAGE_VERTEX_BUFFER_BIT) &&
           upload(indices, indexData.data(), indexData.size() * sizeof(uint32_t),
                  VK_BUFFER_USAGE_INDEX_BUFFER_BIT) &&
           graphics::createPipeline(context.render_pass, context.swapchain_extent, pipeline) &&
           graphics::createDescriptorPool(1, descriptorPool) &&
           graphics::allocateDescriptorSet(descriptorPool, pipeline.descriptor_set_layout, descriptor);
}

void shutdown() {
    vkDeviceWaitIdle(context.device);
    graphics::destroyDescriptorSet(descriptor);
    graphics::destroyDescriptorPool(descriptorPool);
    graphics::destroyPipeline(pipeline);
    graphics::destroyBuffer(indices);
    graphics::destroyBuffer(vertices);
}

void update(double) {
    ImGui::SetNextWindowPos({14, 14}, ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize({370, 0}, ImGuiCond_FirstUseEver);
    ImGui::Begin("Lab 1 - Variant 5");
    ImGui::PushItemWidth(210);
    ImGui::TextUnformatted("Sphere: 99 vertices, 140 triangles");
    ImGui::TextUnformatted("Basic task: one object");
    ImGui::SliderFloat("Camera distance", &cameraDistance, 2.5f, 8.0f);
    ImGui::SliderFloat("Field of view", &fieldOfView, 30.0f, 80.0f, "%.0f deg");
    if (ImGui::Button("Reset view")) {
        cameraDistance = 4.8f;
        fieldOfView = 45.0f;
    }
    ImGui::PopItemWidth();
    ImGui::End();

    graphics::UniformBufferObject data{};
    data.model = glm::scale(glm::mat4(1), glm::vec3(2.4f));
    data.view = glm::lookAtRH(glm::vec3(0, 1.2f, cameraDistance), glm::vec3(0), glm::vec3(0, 1, 0));
    const auto extent = context.swapchain_extent;
    data.proj = glm::perspectiveRH_ZO(glm::radians(fieldOfView), float(extent.width) / extent.height, 0.1f, 100.0f);
    data.proj[1][1] *= -1;
    std::memcpy(descriptor.mapped_data, &data, sizeof(data));
    vmaFlushAllocation(context.allocator, descriptor.uniform_buffer.allocation, 0, sizeof(data));
}

void render(const graphics::internal::FrameData& frame) {
    const auto cmd = frame.command_buffer;
    const auto extent = context.swapchain_extent;
    vkResetCommandBuffer(cmd, 0);
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cmd, &begin);

    VkClearValue clear[2]{};
    clear[0].color = {{0.018f, 0.026f, 0.042f, 1.0f}};
    clear[1].depthStencil = {1.0f, 0};
    VkRenderPassBeginInfo renderPass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    renderPass.renderPass = context.render_pass;
    renderPass.framebuffer = frame.framebuffer;
    renderPass.renderArea.extent = extent;
    renderPass.clearValueCount = 2;
    renderPass.pClearValues = clear;
    vkCmdBeginRenderPass(cmd, &renderPass, VK_SUBPASS_CONTENTS_INLINE);
    const VkViewport viewport{0, 0, float(extent.width), float(extent.height), 0, 1};
    const VkRect2D scissor{{0, 0}, extent};
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdSetScissor(cmd, 0, 1, &scissor);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.pipeline);
    constexpr VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &vertices.buffer, &zero);
    vkCmdBindIndexBuffer(cmd, indices.buffer, 0, VK_INDEX_TYPE_UINT32);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline.layout,
                            0, 1, &descriptor.set, 0, nullptr);
    vkCmdDrawIndexed(cmd, sphere::indexCount, 1, 0, 0, 0);
    vkCmdEndRenderPass(cmd);
    vkEndCommandBuffer(cmd);
}

} // namespace application
