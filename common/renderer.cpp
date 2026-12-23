#include "renderer.hpp"
#include "../lab2/source/lighting.hpp"
#include "resources.hpp"
#include "sphere.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <array>
#include <cstddef>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#if CG_LAB >= 3
#include "../lab3/source/texture.hpp"
#endif
#if CG_LAB == 4
#include "../lab4/source/shadow.hpp"
#endif

namespace scene {
using namespace graphics;
using internal::context;

using Vertex = sphere::Vertex;
struct alignas(16) SceneData {
    glm::mat4 viewProjection, lightViewProjection;
    glm::vec4 cameraPosition, toLight, lightColorIntensity, ambientColorIntensity;
    glm::uvec4 counts;
};
struct alignas(16) ModelData {
    glm::mat4 transform;
    glm::vec4 albedo, specularShininess;
};
static_assert(sizeof(SceneData) == 208 && sizeof(ModelData) == 96);

constexpr bool textured = CG_LAB >= 3;
constexpr bool shadows = CG_LAB == 4;
constexpr uint32_t modelCount = shadows ? 2 : 1;
constexpr uint32_t sphereIndices = sphere::indexCount;
constexpr auto modelDescriptor = textured ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC
                                          : VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;

Settings settings;
struct GpuLight {
    glm::vec4 position, colorPower, axisInner, outer;
};
struct Effects { float time, glow; int animate, highlights; };
Buffer vertices, indices, sceneBuffer, modelBuffer, lights[2];
size_t capacities[2]{};
Image maps[7];
constexpr uint32_t materialCount = textured ? 3 : 1;
VkDeviceSize modelStride = sizeof(ModelData);
VkDescriptorSetLayout layouts[2]{};
VkDescriptorPool descriptorPool{};
VkDescriptorSet globalSet{}, materials[materialCount]{};
VkPipelineLayout pipelineLayout{};
VkPipeline pipeline{}, shadowPipeline{};
#if CG_LAB == 4
shadow::Map shadowMap;
#endif

void createGeometry() {
    std::vector<Vertex> vertexData;
    std::vector<uint32_t> indexData;
    sphere::generate(vertexData, indexData);
    auto face = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, float uvScale = 1.0f) {
        const auto first = uint32_t(vertexData.size());
        const auto normal = glm::normalize(glm::cross(b - a, c - a));
        vertexData.insert(vertexData.end(), {{a, normal, {0, uvScale}}, {b, normal, {uvScale, uvScale}},
                                            {c, normal, {uvScale, 0}}, {d, normal, {0, 0}}});
        indexData.insert(indexData.end(), {first, first + 1, first + 2, first, first + 2, first + 3});
    };
    if constexpr (shadows) face({-4,0,4}, {4,0,4}, {4,0,-4}, {-4,0,-4}, 4.0f);

    auto upload = [](Buffer& buffer, const void* data, size_t size, VkBufferUsageFlags usage) {
        if constexpr (textured) uploadGeometry(buffer, data, size, usage);
        else {
            createBuffer(buffer, size, usage, true);
            writeBuffer(buffer, data, size);
        }
    };
    upload(vertices, vertexData.data(), vertexData.size() * sizeof(Vertex), VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    upload(indices, indexData.data(), indexData.size() * sizeof(uint32_t), VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
}

void bindBuffer(VkDescriptorSet set, uint32_t binding, Buffer& buffer,
                VkDescriptorType type, VkDeviceSize size) {
    VkDescriptorBufferInfo info{buffer.handle, 0, size};
    VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
    w.dstSet = set;
    w.dstBinding = binding;
    w.descriptorCount = 1;
    w.descriptorType = type;
    w.pBufferInfo = &info;
    vkUpdateDescriptorSets(context.device, 1, &w, 0, nullptr);
}

void uploadLights(int index, const std::vector<Light>& sources) {
    auto& buffer = lights[index];
    if (!buffer.handle || capacities[index] < sources.size()) {
        destroy(buffer);
        capacities[index] = sources.size() * 2 + 1;
        createBuffer(buffer, capacities[index] * sizeof(GpuLight), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, true);
        bindBuffer(globalSet, index + 1, buffer, VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, VK_WHOLE_SIZE);
    }
    std::vector<GpuLight> data;
    for (const auto& l : sources)
        data.push_back({{l.position, 1}, {l.color, l.power},
                        {direction(l.yaw, l.pitch), std::cos(glm::radians(l.inner))},
                        {std::cos(glm::radians(l.outer)), 0, 0, 0}});
    if (!data.empty()) writeBuffer(buffer, data.data(), data.size() * sizeof(GpuLight));
}

void createDescriptors() {
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(context.physical_device, &properties);
    const auto alignment = properties.limits.minUniformBufferOffsetAlignment;
    modelStride = ((sizeof(ModelData) + alignment - 1) / alignment) * alignment;
    createBuffer(sceneBuffer, sizeof(SceneData), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);
    createBuffer(modelBuffer, modelStride * modelCount, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, true);

    constexpr auto both = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
    constexpr auto sampler = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    constexpr auto storage = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
    VkDescriptorSetLayoutBinding globals[] = {
        {0, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1, both, nullptr},
        {1, storage, 1, both, nullptr}, {2, storage, 1, both, nullptr},
        {3, sampler, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
    };
    VkDescriptorSetLayoutBinding local[] = {
        {0, modelDescriptor, 1, both, nullptr},
        {1, sampler, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {2, sampler, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr},
        {3, sampler, 1, VK_SHADER_STAGE_FRAGMENT_BIT, nullptr}
    };
    VkDescriptorSetLayoutCreateInfo layout{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};
    layout.bindingCount = shadows ? 4 : 3;
    layout.pBindings = globals;
    check(vkCreateDescriptorSetLayout(context.device, &layout, nullptr, &layouts[0]), "scene layout");
    layout.bindingCount = textured ? 4 : 1;
    layout.pBindings = local;
    check(vkCreateDescriptorSetLayout(context.device, &layout, nullptr, &layouts[1]), "material layout");
    VkDescriptorPoolSize sizes[] = {
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, textured ? 1u : 2u}, {storage, 2},
        {VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC, materialCount},
        {sampler, 3 * materialCount + (shadows ? 1u : 0u)}
    };
    VkDescriptorPoolCreateInfo pool{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};
    pool.maxSets = materialCount + 1;
    pool.poolSizeCount = textured ? 4 : 2;
    pool.pPoolSizes = sizes;
    check(vkCreateDescriptorPool(context.device, &pool, nullptr, &descriptorPool), "descriptor pool");
    auto allocate = [](VkDescriptorSet& set, int type) {
        VkDescriptorSetAllocateInfo alloc{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};
        alloc.descriptorPool = descriptorPool;
        alloc.descriptorSetCount = 1;
        alloc.pSetLayouts = &layouts[type];
        check(vkAllocateDescriptorSets(context.device, &alloc, &set), "descriptor set");
    };
    auto bindImage = [](VkDescriptorSet set, uint32_t binding, Image& image, VkImageLayout state) {
        VkDescriptorImageInfo info{image.sampler, image.view, state};
        VkWriteDescriptorSet w{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};
        w.dstSet = set;
        w.dstBinding = binding;
        w.descriptorCount = 1;
        w.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w.pImageInfo = &info;
        vkUpdateDescriptorSets(context.device, 1, &w, 0, nullptr);
    };
    allocate(globalSet, 0);
    bindBuffer(globalSet, 0, sceneBuffer, VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, sizeof(SceneData));
#if CG_LAB == 4
    bindImage(globalSet, 3, shadowMap.depth, VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL);
#endif
    constexpr int channels[][3] = {{0,1,2}, {3,4,6}, {5,6,6}};
    for (uint32_t m = 0; m < materialCount; ++m) {
        allocate(materials[m], 1);
        bindBuffer(materials[m], 0, modelBuffer, modelDescriptor, sizeof(ModelData));
        if constexpr (textured)
            for (int c = 0; c < 3; ++c)
                bindImage(materials[m], c+1, maps[channels[m][c]], VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    }
    const VkPushConstantRange range{VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Effects)};
    VkPipelineLayoutCreateInfo info{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};
    info.setLayoutCount = 2;
    info.pSetLayouts = layouts;
    info.pushConstantRangeCount = textured ? 1 : 0;
    info.pPushConstantRanges = &range;
    check(vkCreatePipelineLayout(context.device, &info, nullptr, &pipelineLayout), "pipeline layout");
}

struct ShaderModule {
    VkShaderModule handle{};
    explicit ShaderModule(const char* filename) {
        if (!filename) return;
        const std::string path = std::string(CG_ASSET_DIR) + '/' + filename;
        std::ifstream file(path, std::ios::binary | std::ios::ate);
        const auto size = file.tellg();
        if (size <= 0 || size % 4 != 0) throw std::runtime_error("Invalid SPIR-V file: " + path);
        std::vector<uint32_t> words(size_t(size) / 4);
        file.seekg(0);
        if (!file.read(reinterpret_cast<char*>(words.data()), size)) throw std::runtime_error("Cannot read " + path);
        VkShaderModuleCreateInfo info{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};
        info.codeSize = size_t(size);
        info.pCode = words.data();
        check(vkCreateShaderModule(context.device, &info, nullptr, &handle), "vkCreateShaderModule");
    }
    ~ShaderModule() { if (handle) vkDestroyShaderModule(context.device, handle, nullptr); }
};

void createPipeline(VkPipeline& result, VkFormat shadowFormat = VK_FORMAT_UNDEFINED) {
    const bool depthOnly = shadowFormat != VK_FORMAT_UNDEFINED;
    const ShaderModule vertex(depthOnly ? "shadow.vert.spv" : "scene.vert.spv");
    const ShaderModule fragment(depthOnly ? nullptr : "scene.frag.spv");
    VkPipelineShaderStageCreateInfo stages[] = {
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_VERTEX_BIT, vertex.handle, "main"},
        {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, nullptr, 0, VK_SHADER_STAGE_FRAGMENT_BIT, fragment.handle, "main"},
    };
    const VkVertexInputBindingDescription binding{0, sizeof(Vertex), VK_VERTEX_INPUT_RATE_VERTEX};
    const VkVertexInputAttributeDescription attributes[] = {
        {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position)},
        {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)},
        {2, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)},
    };
    VkPipelineVertexInputStateCreateInfo input{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};
    input.vertexBindingDescriptionCount = 1;
    input.pVertexBindingDescriptions = &binding;
    input.vertexAttributeDescriptionCount = depthOnly ? 1u : (textured ? 3u : 2u);
    input.pVertexAttributeDescriptions = attributes;

    VkPipelineInputAssemblyStateCreateInfo assembly{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo viewport{VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
    viewport.viewportCount = viewport.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo raster{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.lineWidth = 1.0f;
    raster.depthBiasEnable = depthOnly;
    VkPipelineMultisampleStateCreateInfo samples{VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO};
    samples.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo depth{VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
    depth.depthTestEnable = depth.depthWriteEnable = VK_TRUE;
    depth.depthCompareOp = VK_COMPARE_OP_LESS;
    VkPipelineColorBlendAttachmentState color{};
    color.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                           VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO};
    blend.attachmentCount = depthOnly ? 0u : 1u;
    blend.pAttachments = depthOnly ? nullptr : &color;
    constexpr VkDynamicState states[] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR, VK_DYNAMIC_STATE_DEPTH_BIAS};
    VkPipelineDynamicStateCreateInfo dynamic{VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO};
    dynamic.dynamicStateCount = depthOnly ? 3u : 2u;
    dynamic.pDynamicStates = states;

    VkPipelineRenderingCreateInfo rendering{VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO};
    rendering.depthAttachmentFormat = shadowFormat;
    VkGraphicsPipelineCreateInfo info{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};
    info.pNext = depthOnly ? &rendering : nullptr;
    info.stageCount = depthOnly ? 1u : 2u;
    info.pStages = stages;
    info.pVertexInputState = &input;
    info.pInputAssemblyState = &assembly;
    info.pViewportState = &viewport;
    info.pRasterizationState = &raster;
    info.pMultisampleState = &samples;
    info.pDepthStencilState = &depth;
    info.pColorBlendState = &blend;
    info.pDynamicState = &dynamic;
    info.layout = pipelineLayout;
    info.renderPass = depthOnly ? VK_NULL_HANDLE : context.render_pass;
    check(vkCreateGraphicsPipelines(context.device, VK_NULL_HANDLE, 1, &info, nullptr, &result), "vkCreateGraphicsPipelines");
}

void draw(VkCommandBuffer cmd, VkPipeline activePipeline) {
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, activePipeline);
    constexpr VkDeviceSize zero = 0;
    vkCmdBindVertexBuffers(cmd, 0, 1, &vertices.handle, &zero);
    vkCmdBindIndexBuffer(cmd, indices.handle, 0, VK_INDEX_TYPE_UINT32);
    for (uint32_t object = 0; object < modelCount; ++object) {
        const auto offset = uint32_t(modelStride * object);
        VkDescriptorSet sets[] = {globalSet, materials[settings.material[object]]};
        vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout,
                                0, 2, sets, textured ? 1 : 0, textured ? &offset : nullptr);
        if (textured && activePipeline == pipeline) {
            Effects effects{settings.time, settings.useEmission ? settings.glow : 0.f,
                            object == 0 && settings.animate, settings.useSpecular ? (settings.material[object] == 1 ? 2 : 1) : 0};
            vkCmdPushConstants(cmd, pipelineLayout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(effects), &effects);
        }
        uint32_t instances = 1;
        if (!object && settings.markers && activePipeline == pipeline)
            instances += uint32_t(settings.points.size() + settings.spots.size());
        vkCmdDrawIndexed(cmd, object == 0 ? sphereIndices : 6, instances, object == 0 ? 0 : sphereIndices, 0, 0);
    }
}

void updateUniforms() {
    const glm::vec3 up{0,1,0};
    const auto light = direction(settings.lightYaw, settings.lightElevation);
    SceneData scene{cameraMatrix(), glm::mat4(1), glm::vec4(settings.eye, 1), glm::vec4(light, 0),
                    glm::vec4(settings.lightColor, settings.lightIntensity),
                    glm::vec4(settings.ambientColor, settings.ambientIntensity)};
    if constexpr (shadows) {
        const float half = settings.shadowHalfWidth;
        auto lightProjection = glm::orthoRH_ZO(-half, half, -half, half, 0.1f, 25.0f);
        lightProjection[1][1] *= -1;
        scene.lightViewProjection = lightProjection * glm::lookAtRH(light * 10.0f, glm::vec3(0), up);
    }
    const bool spot = shadows && settings.spotShadow && !settings.spots.empty();
    scene.counts = {settings.points.size(), settings.spots.size(), spot, 0};
    if (spot) {
        const auto& l = settings.spots.front();
        auto cone = glm::perspectiveRH_ZO(glm::radians(2*l.outer), 1.f, 0.08f, 35.f);
        cone[1][1] *= -1;
        scene.lightViewProjection = cone * glm::lookAtRH(l.position, l.position + direction(l.yaw,l.pitch), up);
    }
    uploadLights(0, settings.points);
    uploadLights(1, settings.spots);
    if (settings.markers) drawCones(scene.viewProjection);
    writeBuffer(sceneBuffer, &scene, sizeof(scene));
    const ModelData sphereModel{glm::scale(glm::translate(glm::mat4(1), glm::vec3(0, shadows ? 0.9f : 0, 0)), glm::vec3(1.8f)),
                          glm::vec4(settings.albedo, 1), glm::vec4(settings.specular, settings.shininess)};
    writeBuffer(modelBuffer, &sphereModel, sizeof(sphereModel));
    if constexpr (shadows) {
        const ModelData floor{glm::mat4(1), glm::vec4(1), glm::vec4(0.05f, 0.05f, 0.05f, 16)};
        writeBuffer(modelBuffer, &floor, sizeof(floor), modelStride);
    }
}


bool initializeRenderer() {
    try {
        createGeometry();
#if CG_LAB >= 3
        constexpr const char* names[] = {"ocean", "gloss", "emission", "tiles", "polish", "floor", "black"};
        for (int i=0; i<7; ++i)
            texture::load(maps[i], (std::string(CG_ASSET_DIR "/") + names[i] + ".tga").c_str());
#endif
#if CG_LAB == 4
        shadow::create(shadowMap);
#endif
        createDescriptors();
        createPipeline(pipeline);
#if CG_LAB == 4
        createPipeline(shadowPipeline, shadowMap.format);
#endif
        return true;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return false;
    }
}

void shutdownRenderer() {
    vkDeviceWaitIdle(context.device);
    if (shadowPipeline) vkDestroyPipeline(context.device, shadowPipeline, nullptr);
    if (pipeline) vkDestroyPipeline(context.device, pipeline, nullptr);
    if (pipelineLayout) vkDestroyPipelineLayout(context.device, pipelineLayout, nullptr);
    if (descriptorPool) vkDestroyDescriptorPool(context.device, descriptorPool, nullptr);
    for (auto l : layouts) if (l) vkDestroyDescriptorSetLayout(context.device, l, nullptr);
#if CG_LAB == 4
    destroy(shadowMap.depth);
#endif
    for (auto& map : maps) destroy(map);
    for (auto& buffer : lights) destroy(buffer);
    destroy(modelBuffer);
    destroy(sceneBuffer);
    destroy(indices);
    destroy(vertices);
}

void renderScene(const internal::FrameData& frame) {
    auto cmd = frame.command_buffer;
    vkResetCommandBuffer(cmd, 0);
    VkCommandBufferBeginInfo begin{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};
    vkBeginCommandBuffer(cmd, &begin);
#if CG_LAB == 4
    shadow::begin(shadowMap, cmd, settings.bias, settings.slopeBias);
    draw(cmd, shadowPipeline);
    shadow::end(shadowMap, cmd);
#endif
    VkClearValue clear[2]{};
    clear[0].color = backgroundColor(settings);
    clear[1].depthStencil = {1.0f, 0};
    VkRenderPassBeginInfo renderPass{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};
    renderPass.renderPass = context.render_pass;
    renderPass.framebuffer = frame.framebuffer;
    renderPass.renderArea.extent = context.swapchain_extent;
    renderPass.clearValueCount = 2;
    renderPass.pClearValues = clear;
    vkCmdBeginRenderPass(cmd, &renderPass, VK_SUBPASS_CONTENTS_INLINE);
    setViewport(cmd, context.swapchain_extent);
    draw(cmd, pipeline);
    vkCmdEndRenderPass(cmd);
    vkEndCommandBuffer(cmd);
}

}
