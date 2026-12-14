#include "VulkanDevice.hpp"

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

#include "color_frag_spv.h"
#include "color_vert_spv.h"

#include <algorithm>
#include <cstring>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace modusui::rendering {
namespace {

[[noreturn]] void FailVk(const char* what, VkResult result, const char* file, int line) {
    throw std::runtime_error("ModusUi Vulkan: " + std::string(what) + " failed with VkResult " +
                             std::to_string(result) + " at " + file + ":" + std::to_string(line));
}

#define VK_CHECK(call)                                                                            \
    do {                                                                                          \
        VkResult result = (call);                                                                 \
        if (result != VK_SUCCESS) {                                                               \
            FailVk(#call, result, __FILE__, __LINE__);                                            \
        }                                                                                         \
    } while (0)

constexpr int FRAMES_IN_FLIGHT = 2;

struct SwapImpl final : rhi::RhiSwapchain {
    VkSurfaceKHR Surface = VK_NULL_HANDLE;
    VkSwapchainKHR Swapchain = VK_NULL_HANDLE;
    VkFormat Format = VK_FORMAT_UNDEFINED;
    std::vector<VkImage> Images;
    std::vector<VkImageView> Views;
    std::vector<VkFramebuffer> Framebuffers;
    std::vector<VkSemaphore> RenderFinished;
    int W = 0;
    int H = 0;
    int PendingW = 0;
    int PendingH = 0;
    std::uint32_t ImageIndex = 0;
    bool NeedsRecreate = false;

    void Resize(int width, int height) override {
        PendingW = width;
        PendingH = height;
        NeedsRecreate = true;
    }
    int Width() const override { return W; }
    int Height() const override { return H; }
};

struct TexImpl final : rhi::RhiTexture {
    VkImage Image = VK_NULL_HANDLE;
    VkDeviceMemory Memory = VK_NULL_HANDLE;
    VkImageView View = VK_NULL_HANDLE;
    VkSampler Sampler = VK_NULL_HANDLE;
    VkDescriptorSet Set = VK_NULL_HANDLE;
    int W = 0;
    int H = 0;
    int Width() const override { return W; }
    int Height() const override { return H; }
    std::size_t GpuBytes() const override {
        return static_cast<std::size_t>(W) * static_cast<std::size_t>(H) * 4;
    }
};

struct DynBuffer {
    VkBuffer Buffer = VK_NULL_HANDLE;
    VkDeviceMemory Memory = VK_NULL_HANDLE;
    VkDeviceSize Capacity = 0;
    void* Mapped = nullptr;
};

struct PipelineBundle {
    VkRenderPass RenderPass = VK_NULL_HANDLE;
    VkPipelineLayout Layout = VK_NULL_HANDLE;
    VkPipeline Pipeline = VK_NULL_HANDLE;
};

} // namespace

struct VulkanDeviceImpl {
    VkInstance Instance = VK_NULL_HANDLE;
    VkPhysicalDevice Physical = VK_NULL_HANDLE;
    VkDevice Device = VK_NULL_HANDLE;
    VkQueue Queue = VK_NULL_HANDLE;
    std::uint32_t GraphicsFamily = 0;
    VkPhysicalDeviceMemoryProperties MemProps{};
    VkDescriptorSetLayout DescriptorLayout = VK_NULL_HANDLE;
    VkDescriptorPool DescriptorPool = VK_NULL_HANDLE;
    VkCommandPool CommandPool = VK_NULL_HANDLE;
    std::vector<VkCommandBuffer> CommandBuffers;
    std::vector<VkSemaphore> ImageAvailable;
    std::vector<VkFence> Fences;
    std::map<VkFormat, PipelineBundle> Bundles;
    std::vector<TexImpl*> LiveTextures;
    std::vector<std::pair<TexImpl*, std::uint64_t>> RetiredTextures;
    std::vector<std::pair<DynBuffer, std::uint64_t>> RetiredBuffers;
    std::vector<SwapImpl*> Swaps;
    DynBuffer VertexBuffers[FRAMES_IN_FLIGHT];
    DynBuffer IndexBuffers[FRAMES_IN_FLIGHT];
    VkDeviceSize VertexCursor[FRAMES_IN_FLIGHT] = {};
    VkDeviceSize IndexCursor[FRAMES_IN_FLIGHT] = {};
    TexImpl* WhiteTexture = nullptr;
    VkClearColorValue ClearColor{{0.055f, 0.055f, 0.07f, 1.0f}};
    int CurrentSlot = 0;
    std::uint64_t FrameCounter = 0;
    bool FrameActive = false;
    SwapImpl* ActiveSwap = nullptr;
};

namespace {

std::uint32_t FindMemoryType(const VulkanDeviceImpl& impl, std::uint32_t typeBits,
                             VkMemoryPropertyFlags flags) {
    for (std::uint32_t i = 0; i < impl.MemProps.memoryTypeCount; ++i) {
        if ((typeBits & (1u << i)) &&
            (impl.MemProps.memoryTypes[i].propertyFlags & flags) == flags) {
            return i;
        }
    }
    throw std::runtime_error("ModusUi Vulkan: no suitable memory type");
}

VkShaderModule CreateShader(VkDevice device, const std::uint32_t* code, std::size_t words) {
    VkShaderModuleCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    info.codeSize = words * sizeof(std::uint32_t);
    info.pCode = code;
    VkShaderModule module = VK_NULL_HANDLE;
    VK_CHECK(vkCreateShaderModule(device, &info, nullptr, &module));
    return module;
}

DynBuffer CreateDynBuffer(VulkanDeviceImpl& impl, VkDeviceSize bytes, VkBufferUsageFlags usage) {
    bytes = std::max<VkDeviceSize>(bytes, 1);
    DynBuffer buffer;
    buffer.Capacity = bytes;
    VkBufferCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    info.size = bytes;
    info.usage = usage;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VK_CHECK(vkCreateBuffer(impl.Device, &info, nullptr, &buffer.Buffer));
    VkMemoryRequirements requirements{};
    vkGetBufferMemoryRequirements(impl.Device, buffer.Buffer, &requirements);
    VkMemoryAllocateInfo alloc{};
    alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc.allocationSize = requirements.size;
    alloc.memoryTypeIndex = FindMemoryType(impl, requirements.memoryTypeBits,
                                           VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT |
                                               VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);
    VK_CHECK(vkAllocateMemory(impl.Device, &alloc, nullptr, &buffer.Memory));
    vkBindBufferMemory(impl.Device, buffer.Buffer, buffer.Memory, 0);
    VK_CHECK(vkMapMemory(impl.Device, buffer.Memory, 0, bytes, 0, &buffer.Mapped));
    return buffer;
}

void DestroyDynBuffer(VkDevice device, DynBuffer& buffer) {
    if (buffer.Buffer == VK_NULL_HANDLE) {
        return;
    }
    vkUnmapMemory(device, buffer.Memory);
    vkDestroyBuffer(device, buffer.Buffer, nullptr);
    vkFreeMemory(device, buffer.Memory, nullptr);
    buffer = {};
}

void EnsureCapacity(VulkanDeviceImpl& impl, DynBuffer& buffer, VkDeviceSize needed,
                    VkBufferUsageFlags usage) {
    if (buffer.Capacity >= needed) {
        return;
    }
    VkDeviceSize newCapacity = buffer.Capacity == 0 ? 1024 * 1024 : buffer.Capacity * 2;
    while (newCapacity < needed) {
        newCapacity *= 2;
    }
    if (buffer.Buffer != VK_NULL_HANDLE) {
        impl.RetiredBuffers.emplace_back(buffer, impl.FrameCounter + FRAMES_IN_FLIGHT + 1);
    }
    buffer = CreateDynBuffer(impl, newCapacity, usage);
}

VkCommandBuffer BeginOneTime(VulkanDeviceImpl& impl) {
    VkCommandBufferAllocateInfo alloc{};
    alloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    alloc.commandPool = impl.CommandPool;
    alloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    alloc.commandBufferCount = 1;
    VkCommandBuffer cmd = VK_NULL_HANDLE;
    VK_CHECK(vkAllocateCommandBuffers(impl.Device, &alloc, &cmd));
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    VK_CHECK(vkBeginCommandBuffer(cmd, &begin));
    return cmd;
}

void EndOneTime(VulkanDeviceImpl& impl, VkCommandBuffer cmd) {
    VK_CHECK(vkEndCommandBuffer(cmd));
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    VK_CHECK(vkQueueSubmit(impl.Queue, 1, &submit, VK_NULL_HANDLE));
    vkQueueWaitIdle(impl.Queue);
    vkFreeCommandBuffers(impl.Device, impl.CommandPool, 1, &cmd);
}

void TransitionImage(VulkanDeviceImpl& impl, VkCommandBuffer cmd, VkImage image,
                     VkImageLayout from, VkImageLayout to) {
    (void)impl;
    VkImageMemoryBarrier barrier{};
    barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    barrier.oldLayout = from;
    barrier.newLayout = to;
    barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.layerCount = 1;
    if (from == VK_IMAGE_LAYOUT_UNDEFINED) {
        barrier.srcAccessMask = 0;
    } else if (from == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    } else {
        barrier.srcAccessMask = VK_ACCESS_SHADER_READ_BIT;
    }
    if (to == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL) {
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
    } else {
        barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
    }
    const VkPipelineStageFlags srcStage = from == VK_IMAGE_LAYOUT_UNDEFINED
                                              ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
                                              : (from == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
                                                     ? VK_PIPELINE_STAGE_TRANSFER_BIT
                                                     : VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT);
    const VkPipelineStageFlags dstStage = to == VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
                                              ? VK_PIPELINE_STAGE_TRANSFER_BIT
                                              : VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
    vkCmdPipelineBarrier(cmd, srcStage, dstStage, 0, 0, nullptr, 0, nullptr, 1, &barrier);
}

void UploadRegion(VulkanDeviceImpl& impl, TexImpl* texture, int x, int y, int width, int height,
                  const void* pixels, int channels) {
    const std::size_t pixelCount = static_cast<std::size_t>(width) * height;
    std::vector<std::uint8_t> rgba(pixelCount * 4);
    if (channels == 1) {
        const auto* src = static_cast<const std::uint8_t*>(pixels);
        for (std::size_t i = 0; i < pixelCount; ++i) {
            rgba[i * 4 + 0] = 255;
            rgba[i * 4 + 1] = 255;
            rgba[i * 4 + 2] = 255;
            rgba[i * 4 + 3] = src[i];
        }
    } else {
        std::memcpy(rgba.data(), pixels, pixelCount * 4);
    }
    DynBuffer staging = CreateDynBuffer(impl, rgba.size(), VK_BUFFER_USAGE_TRANSFER_SRC_BIT);
    std::memcpy(staging.Mapped, rgba.data(), rgba.size());

    VkCommandBuffer cmd = BeginOneTime(impl);
    VkBufferImageCopy region{};
    region.bufferOffset = 0;
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = {x, y, 0};
    region.imageExtent = {static_cast<std::uint32_t>(width),
                          static_cast<std::uint32_t>(height), 1};
    TransitionImage(impl, cmd, texture->Image, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
                    VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
    vkCmdCopyBufferToImage(cmd, staging.Buffer, texture->Image,
                           VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
    TransitionImage(impl, cmd, texture->Image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    EndOneTime(impl, cmd);
    DestroyDynBuffer(impl.Device, staging);
}

TexImpl* CreateTextureImpl(VulkanDeviceImpl& impl, int width, int height) {
    auto* texture = new TexImpl();
    texture->W = std::max(1, width);
    texture->H = std::max(1, height);
    VkImageCreateInfo info{};
    info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    info.imageType = VK_IMAGE_TYPE_2D;
    info.format = VK_FORMAT_R8G8B8A8_SRGB;
    info.extent = {static_cast<std::uint32_t>(texture->W),
                   static_cast<std::uint32_t>(texture->H), 1};
    info.mipLevels = 1;
    info.arrayLayers = 1;
    info.samples = VK_SAMPLE_COUNT_1_BIT;
    info.tiling = VK_IMAGE_TILING_OPTIMAL;
    info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
    info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    VK_CHECK(vkCreateImage(impl.Device, &info, nullptr, &texture->Image));
    VkMemoryRequirements requirements{};
    vkGetImageMemoryRequirements(impl.Device, texture->Image, &requirements);
    VkMemoryAllocateInfo alloc{};
    alloc.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    alloc.allocationSize = requirements.size;
    alloc.memoryTypeIndex =
        FindMemoryType(impl, requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    VK_CHECK(vkAllocateMemory(impl.Device, &alloc, nullptr, &texture->Memory));
    vkBindImageMemory(impl.Device, texture->Image, texture->Memory, 0);

    VkImageViewCreateInfo view{};
    view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view.image = texture->Image;
    view.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view.format = VK_FORMAT_R8G8B8A8_SRGB;
    view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    view.subresourceRange.levelCount = 1;
    view.subresourceRange.layerCount = 1;
    VK_CHECK(vkCreateImageView(impl.Device, &view, nullptr, &texture->View));

    VkSamplerCreateInfo sampler{};
    sampler.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler.magFilter = VK_FILTER_LINEAR;
    sampler.minFilter = VK_FILTER_LINEAR;
    sampler.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
    sampler.maxAnisotropy = 1.0f;
    VK_CHECK(vkCreateSampler(impl.Device, &sampler, nullptr, &texture->Sampler));

    VkDescriptorSetAllocateInfo setAlloc{};
    setAlloc.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    setAlloc.descriptorPool = impl.DescriptorPool;
    setAlloc.descriptorSetCount = 1;
    setAlloc.pSetLayouts = &impl.DescriptorLayout;
    VK_CHECK(vkAllocateDescriptorSets(impl.Device, &setAlloc, &texture->Set));

    VkDescriptorImageInfo imageInfo{};
    imageInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    imageInfo.imageView = texture->View;
    imageInfo.sampler = texture->Sampler;
    VkWriteDescriptorSet write{};
    write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
    write.dstSet = texture->Set;
    write.dstBinding = 0;
    write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    write.descriptorCount = 1;
    write.pImageInfo = &imageInfo;
    vkUpdateDescriptorSets(impl.Device, 1, &write, 0, nullptr);

    VkCommandBuffer cmd = BeginOneTime(impl);
    TransitionImage(impl, cmd, texture->Image, VK_IMAGE_LAYOUT_UNDEFINED,
                    VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
    EndOneTime(impl, cmd);
    impl.LiveTextures.push_back(texture);
    return texture;
}

void DestroyTextureImpl(VulkanDeviceImpl& impl, TexImpl* texture) {
    vkDestroySampler(impl.Device, texture->Sampler, nullptr);
    vkDestroyImageView(impl.Device, texture->View, nullptr);
    vkDestroyImage(impl.Device, texture->Image, nullptr);
    vkFreeMemory(impl.Device, texture->Memory, nullptr);
    delete texture;
}

PipelineBundle& GetBundle(VulkanDeviceImpl& impl, VkFormat format) {
    auto it = impl.Bundles.find(format);
    if (it != impl.Bundles.end()) {
        return it->second;
    }
    PipelineBundle bundle;
    VkAttachmentDescription attachment{};
    attachment.format = format;
    attachment.samples = VK_SAMPLE_COUNT_1_BIT;
    attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;
    VkAttachmentReference colorRef{0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorRef;
    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
    VkRenderPassCreateInfo passInfo{};
    passInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    passInfo.attachmentCount = 1;
    passInfo.pAttachments = &attachment;
    passInfo.subpassCount = 1;
    passInfo.pSubpasses = &subpass;
    passInfo.dependencyCount = 1;
    passInfo.pDependencies = &dependency;
    VK_CHECK(vkCreateRenderPass(impl.Device, &passInfo, nullptr, &bundle.RenderPass));

    VkPushConstantRange pushRange{};
    pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
    pushRange.offset = 0;
    pushRange.size = sizeof(float) * 2;
    VkPipelineLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    layoutInfo.setLayoutCount = 1;
    layoutInfo.pSetLayouts = &impl.DescriptorLayout;
    layoutInfo.pushConstantRangeCount = 1;
    layoutInfo.pPushConstantRanges = &pushRange;
    VK_CHECK(vkCreatePipelineLayout(impl.Device, &layoutInfo, nullptr, &bundle.Layout));

    VkShaderModule vert = CreateShader(impl.Device, color_vert_spv,
                                       sizeof(color_vert_spv) / sizeof(std::uint32_t));
    VkShaderModule frag = CreateShader(impl.Device, color_frag_spv,
                                       sizeof(color_frag_spv) / sizeof(std::uint32_t));
    VkPipelineShaderStageCreateInfo stages[2]{};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
    stages[0].module = vert;
    stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
    stages[1].module = frag;
    stages[1].pName = "main";

    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(rhi::Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    VkVertexInputAttributeDescription attributes[3]{};
    attributes[0].location = 0;
    attributes[0].format = VK_FORMAT_R32G32_SFLOAT;
    attributes[0].offset = offsetof(rhi::Vertex, X);
    attributes[1].location = 1;
    attributes[1].format = VK_FORMAT_R32G32_SFLOAT;
    attributes[1].offset = offsetof(rhi::Vertex, U);
    attributes[2].location = 2;
    attributes[2].format = VK_FORMAT_R32G32B32A32_SFLOAT;
    attributes[2].offset = offsetof(rhi::Vertex, R);
    VkPipelineVertexInputStateCreateInfo vertexInput{};
    vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInput.vertexBindingDescriptionCount = 1;
    vertexInput.pVertexBindingDescriptions = &binding;
    vertexInput.vertexAttributeDescriptionCount = 3;
    vertexInput.pVertexAttributeDescriptions = attributes;

    VkPipelineInputAssemblyStateCreateInfo assembly{};
    assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    VkViewport viewport{0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f};
    VkRect2D scissor{{0, 0}, {1, 1}};
    VkPipelineViewportStateCreateInfo viewportState{};
    viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportState.viewportCount = 1;
    viewportState.pViewports = &viewport;
    viewportState.scissorCount = 1;
    viewportState.pScissors = &scissor;

    VkPipelineRasterizationStateCreateInfo raster{};
    raster.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    raster.polygonMode = VK_POLYGON_MODE_FILL;
    raster.cullMode = VK_CULL_MODE_NONE;
    raster.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    raster.lineWidth = 1.0f;

    VkPipelineMultisampleStateCreateInfo multisample{};
    multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    VkPipelineColorBlendAttachmentState blendAttachment{};
    blendAttachment.blendEnable = VK_TRUE;
    blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
    blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
    blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
    blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
    blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;
    blendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
                                     VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    VkPipelineColorBlendStateCreateInfo blend{};
    blend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    blend.attachmentCount = 1;
    blend.pAttachments = &blendAttachment;

    VkDynamicState dynamicStates[2] = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamicState{};
    dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dynamicState.dynamicStateCount = 2;
    dynamicState.pDynamicStates = dynamicStates;

    VkGraphicsPipelineCreateInfo pipelineInfo{};
    pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineInfo.stageCount = 2;
    pipelineInfo.pStages = stages;
    pipelineInfo.pVertexInputState = &vertexInput;
    pipelineInfo.pInputAssemblyState = &assembly;
    pipelineInfo.pViewportState = &viewportState;
    pipelineInfo.pRasterizationState = &raster;
    pipelineInfo.pMultisampleState = &multisample;
    pipelineInfo.pColorBlendState = &blend;
    pipelineInfo.pDynamicState = &dynamicState;
    pipelineInfo.layout = bundle.Layout;
    pipelineInfo.renderPass = bundle.RenderPass;
    pipelineInfo.subpass = 0;
    VK_CHECK(vkCreateGraphicsPipelines(impl.Device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr,
                                       &bundle.Pipeline));
    vkDestroyShaderModule(impl.Device, vert, nullptr);
    vkDestroyShaderModule(impl.Device, frag, nullptr);

    auto [inserted, ok] = impl.Bundles.emplace(format, bundle);
    (void)ok;
    return inserted->second;
}

void DestroySwapchainObjects(VulkanDeviceImpl& impl, SwapImpl* swap) {
    for (VkFramebuffer fb : swap->Framebuffers) {
        vkDestroyFramebuffer(impl.Device, fb, nullptr);
    }
    for (VkImageView view : swap->Views) {
        vkDestroyImageView(impl.Device, view, nullptr);
    }
    if (swap->Swapchain != VK_NULL_HANDLE) {
        vkDestroySwapchainKHR(impl.Device, swap->Swapchain, nullptr);
    }
    for (VkSemaphore semaphore : swap->RenderFinished) {
        vkDestroySemaphore(impl.Device, semaphore, nullptr);
    }
    swap->RenderFinished.clear();
    swap->Framebuffers.clear();
    swap->Views.clear();
    swap->Images.clear();
    swap->Swapchain = VK_NULL_HANDLE;
}

void BuildSwapchain(VulkanDeviceImpl& impl, SwapImpl* swap, int width, int height) {
    VkSurfaceCapabilitiesKHR caps{};
    VK_CHECK(vkGetPhysicalDeviceSurfaceCapabilitiesKHR(impl.Physical, swap->Surface, &caps));
    std::uint32_t formatCount = 0;
    VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(impl.Physical, swap->Surface, &formatCount,
                                                  nullptr));
    std::vector<VkSurfaceFormatKHR> formats(formatCount);
    VK_CHECK(vkGetPhysicalDeviceSurfaceFormatsKHR(impl.Physical, swap->Surface, &formatCount,
                                                  formats.data()));
    VkFormat chosenFormat = formats.empty() ? VK_FORMAT_B8G8R8A8_SRGB : formats[0].format;
    VkColorSpaceKHR chosenSpace = formats.empty() ? VK_COLOR_SPACE_SRGB_NONLINEAR_KHR
                                                  : formats[0].colorSpace;
    for (const auto& candidate : formats) {
        if (candidate.format == VK_FORMAT_B8G8R8A8_SRGB &&
            candidate.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            chosenFormat = candidate.format;
            chosenSpace = candidate.colorSpace;
            break;
        }
    }
    std::uint32_t modeCount = 0;
    VK_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(impl.Physical, swap->Surface, &modeCount,
                                                      nullptr));
    std::vector<VkPresentModeKHR> modes(modeCount);
    VK_CHECK(vkGetPhysicalDeviceSurfacePresentModesKHR(impl.Physical, swap->Surface, &modeCount,
                                                      modes.data()));
    VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
    for (VkPresentModeKHR mode : modes) {
        if (mode == VK_PRESENT_MODE_MAILBOX_KHR) {
            presentMode = mode;
        }
    }
    VkExtent2D extent = caps.currentExtent;
    if (extent.width == UINT32_MAX) {
        extent.width = std::clamp<std::uint32_t>(std::max(1, width), caps.minImageExtent.width,
                                                 caps.maxImageExtent.width);
        extent.height = std::clamp<std::uint32_t>(std::max(1, height), caps.minImageExtent.height,
                                                  caps.maxImageExtent.height);
    }
    std::uint32_t imageCount = caps.minImageCount + 1;
    if (caps.maxImageCount > 0) {
        imageCount = std::min(imageCount, caps.maxImageCount);
    }
    VkSwapchainCreateInfoKHR info{};
    info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    info.surface = swap->Surface;
    info.minImageCount = imageCount;
    info.imageFormat = chosenFormat;
    info.imageColorSpace = chosenSpace;
    info.imageExtent = extent;
    info.imageArrayLayers = 1;
    info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    info.preTransform = caps.currentTransform;
    info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    info.presentMode = presentMode;
    info.clipped = VK_TRUE;
    VK_CHECK(vkCreateSwapchainKHR(impl.Device, &info, nullptr, &swap->Swapchain));
    swap->Format = chosenFormat;
    swap->W = static_cast<int>(extent.width);
    swap->H = static_cast<int>(extent.height);
    swap->PendingW = swap->W;
    swap->PendingH = swap->H;
    swap->NeedsRecreate = false;

    std::uint32_t actualCount = 0;
    VK_CHECK(vkGetSwapchainImagesKHR(impl.Device, swap->Swapchain, &actualCount, nullptr));
    swap->Images.assign(actualCount, VK_NULL_HANDLE);
    VK_CHECK(vkGetSwapchainImagesKHR(impl.Device, swap->Swapchain, &actualCount,
                                     swap->Images.data()));
    PipelineBundle& bundle = GetBundle(impl, chosenFormat);
    swap->Views.reserve(actualCount);
    swap->Framebuffers.reserve(actualCount);
    for (VkImage image : swap->Images) {
        VkImageViewCreateInfo view{};
        view.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view.image = image;
        view.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view.format = chosenFormat;
        view.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        view.subresourceRange.levelCount = 1;
        view.subresourceRange.layerCount = 1;
        VkImageView imageView = VK_NULL_HANDLE;
        VK_CHECK(vkCreateImageView(impl.Device, &view, nullptr, &imageView));
        swap->Views.push_back(imageView);
        VkFramebufferCreateInfo fb{};
        fb.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        fb.renderPass = bundle.RenderPass;
        fb.attachmentCount = 1;
        fb.pAttachments = &imageView;
        fb.width = static_cast<std::uint32_t>(swap->W);
        fb.height = static_cast<std::uint32_t>(swap->H);
        fb.layers = 1;
        VkFramebuffer framebuffer = VK_NULL_HANDLE;
        VK_CHECK(vkCreateFramebuffer(impl.Device, &fb, nullptr, &framebuffer));
        swap->Framebuffers.push_back(framebuffer);
    }
    swap->RenderFinished.assign(swap->Images.size(), VK_NULL_HANDLE);
    for (VkSemaphore& semaphore : swap->RenderFinished) {
        VkSemaphoreCreateInfo semInfo{};
        semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        VK_CHECK(vkCreateSemaphore(impl.Device, &semInfo, nullptr, &semaphore));
    }
}

void RecreateSwapchain(VulkanDeviceImpl& impl, SwapImpl* swap) {
    vkDeviceWaitIdle(impl.Device);
    DestroySwapchainObjects(impl, swap);
    BuildSwapchain(impl, swap, swap->PendingW, swap->PendingH);
}

void TickRetired(VulkanDeviceImpl& impl) {
    std::vector<std::pair<TexImpl*, std::uint64_t>> remaining;
    for (auto& [texture, readyFrame] : impl.RetiredTextures) {
        if (readyFrame <= impl.FrameCounter) {
            DestroyTextureImpl(impl, texture);
        } else {
            remaining.emplace_back(texture, readyFrame);
        }
    }
    impl.RetiredTextures = std::move(remaining);
    std::vector<std::pair<DynBuffer, std::uint64_t>> remainingBuffers;
    for (auto& [buffer, readyFrame] : impl.RetiredBuffers) {
        if (readyFrame <= impl.FrameCounter) {
            DestroyDynBuffer(impl.Device, buffer);
        } else {
            remainingBuffers.emplace_back(buffer, readyFrame);
        }
    }
    impl.RetiredBuffers = std::move(remainingBuffers);
}

} // namespace

std::unique_ptr<VulkanDevice> VulkanDevice::Create(void* nativeWindow) {
    auto device = std::unique_ptr<VulkanDevice>(new VulkanDevice());
    device->P = std::make_unique<VulkanDeviceImpl>();
    VulkanDeviceImpl& impl = *device->P;

    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "ModusUi";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.pEngineName = "ModusUi";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion = VK_API_VERSION_1_0;

    std::vector<const char*> extensions{VK_KHR_SURFACE_EXTENSION_NAME};
    VkExtensionProperties* platformExts = nullptr;
    std::uint32_t platformExtCount = 0;
    auto* glfwWindow = static_cast<GLFWwindow*>(nativeWindow);
    if (glfwWindow != nullptr) {
        const char** required = glfwGetRequiredInstanceExtensions(&platformExtCount);
        for (std::uint32_t i = 0; i < platformExtCount; ++i) {
            extensions.push_back(required[i]);
        }
    }
    (void)platformExts;

    std::vector<const char*> layers;
#if defined(_DEBUG)
    std::uint32_t layerCount = 0;
    if (vkEnumerateInstanceLayerProperties(&layerCount, nullptr) == VK_SUCCESS) {
        std::vector<VkLayerProperties> available(layerCount);
        vkEnumerateInstanceLayerProperties(&layerCount, available.data());
        for (const auto& layer : available) {
            if (std::strcmp(layer.layerName, "VK_LAYER_KHRONOS_validation") == 0) {
                layers.push_back("VK_LAYER_KHRONOS_validation");
            }
        }
    }
#endif

    VkInstanceCreateInfo instanceInfo{};
    instanceInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    instanceInfo.pApplicationInfo = &appInfo;
    instanceInfo.enabledExtensionCount = static_cast<std::uint32_t>(extensions.size());
    instanceInfo.ppEnabledExtensionNames = extensions.data();
    instanceInfo.enabledLayerCount = static_cast<std::uint32_t>(layers.size());
    instanceInfo.ppEnabledLayerNames = layers.empty() ? nullptr : layers.data();
    VK_CHECK(vkCreateInstance(&instanceInfo, nullptr, &impl.Instance));

    std::uint32_t physicalCount = 0;
    VK_CHECK(vkEnumeratePhysicalDevices(impl.Instance, &physicalCount, nullptr));
    if (physicalCount == 0) {
        throw std::runtime_error("ModusUi Vulkan: no physical device found");
    }
    std::vector<VkPhysicalDevice> physicals(physicalCount);
    VK_CHECK(vkEnumeratePhysicalDevices(impl.Instance, &physicalCount, physicals.data()));
    impl.Physical = physicals[0];
    vkGetPhysicalDeviceMemoryProperties(impl.Physical, &impl.MemProps);

    VkSurfaceKHR probeSurface = VK_NULL_HANDLE;
    bool haveGraphicsPresent = false;
    if (glfwWindow != nullptr) {
        if (glfwCreateWindowSurface(impl.Instance, glfwWindow, nullptr, &probeSurface) !=
            VK_SUCCESS) {
            throw std::runtime_error("ModusUi Vulkan: glfwCreateWindowSurface failed");
        }
    }
    std::uint32_t familyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(impl.Physical, &familyCount, nullptr);
    std::vector<VkQueueFamilyProperties> families(familyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(impl.Physical, &familyCount, families.data());
    for (std::uint32_t i = 0; i < familyCount; ++i) {
        const bool graphics = (families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) != 0;
        bool present = false;
        if (probeSurface != VK_NULL_HANDLE) {
            VkBool32 supported = VK_FALSE;
            vkGetPhysicalDeviceSurfaceSupportKHR(impl.Physical, i, probeSurface, &supported);
            present = supported == VK_TRUE;
        }
        if (graphics && (present || probeSurface == VK_NULL_HANDLE)) {
            impl.GraphicsFamily = i;
            haveGraphicsPresent = true;
            break;
        }
    }
    if (probeSurface != VK_NULL_HANDLE) {
        vkDestroySurfaceKHR(impl.Instance, probeSurface, nullptr);
    }
    if (!haveGraphicsPresent) {
        throw std::runtime_error("ModusUi Vulkan: no graphics+present queue family");
    }

    float priority = 1.0f;
    VkDeviceQueueCreateInfo queueInfo{};
    queueInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueInfo.queueFamilyIndex = impl.GraphicsFamily;
    queueInfo.queueCount = 1;
    queueInfo.pQueuePriorities = &priority;
    const char* deviceExtension = VK_KHR_SWAPCHAIN_EXTENSION_NAME;
    VkPhysicalDeviceFeatures features{};
    VkDeviceCreateInfo deviceInfo{};
    deviceInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceInfo.queueCreateInfoCount = 1;
    deviceInfo.pQueueCreateInfos = &queueInfo;
    deviceInfo.enabledExtensionCount = 1;
    deviceInfo.ppEnabledExtensionNames = &deviceExtension;
    deviceInfo.pEnabledFeatures = &features;
    deviceInfo.enabledLayerCount = 0;
    deviceInfo.ppEnabledLayerNames = nullptr;
    VK_CHECK(vkCreateDevice(impl.Physical, &deviceInfo, nullptr, &impl.Device));
    vkGetDeviceQueue(impl.Device, impl.GraphicsFamily, 0, &impl.Queue);

    VkDescriptorSetLayoutBinding binding{};
    binding.binding = 0;
    binding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    binding.descriptorCount = 1;
    binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
    VkDescriptorSetLayoutCreateInfo layoutInfo{};
    layoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    layoutInfo.bindingCount = 1;
    layoutInfo.pBindings = &binding;
    VK_CHECK(vkCreateDescriptorSetLayout(impl.Device, &layoutInfo, nullptr,
                                         &impl.DescriptorLayout));

    VkDescriptorPoolSize poolSize{};
    poolSize.type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
    poolSize.descriptorCount = 4096;
    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.maxSets = 4096;
    poolInfo.poolSizeCount = 1;
    poolInfo.pPoolSizes = &poolSize;
    poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    VK_CHECK(vkCreateDescriptorPool(impl.Device, &poolInfo, nullptr, &impl.DescriptorPool));

    VkCommandPoolCreateInfo cmdPoolInfo{};
    cmdPoolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cmdPoolInfo.queueFamilyIndex = impl.GraphicsFamily;
    cmdPoolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    VK_CHECK(vkCreateCommandPool(impl.Device, &cmdPoolInfo, nullptr, &impl.CommandPool));

    VkCommandBufferAllocateInfo cmdAlloc{};
    cmdAlloc.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cmdAlloc.commandPool = impl.CommandPool;
    cmdAlloc.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cmdAlloc.commandBufferCount = FRAMES_IN_FLIGHT;
    impl.CommandBuffers.assign(FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
    VK_CHECK(vkAllocateCommandBuffers(impl.Device, &cmdAlloc, impl.CommandBuffers.data()));

    impl.ImageAvailable.assign(FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
    impl.Fences.assign(FRAMES_IN_FLIGHT, VK_NULL_HANDLE);
    for (int i = 0; i < FRAMES_IN_FLIGHT; ++i) {
        VkSemaphoreCreateInfo semInfo{};
        semInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
        VK_CHECK(vkCreateSemaphore(impl.Device, &semInfo, nullptr, &impl.ImageAvailable[i]));
        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;
        VK_CHECK(vkCreateFence(impl.Device, &fenceInfo, nullptr, &impl.Fences[i]));
    }

    const std::uint8_t whitePixel[4] = {255, 255, 255, 255};
    impl.WhiteTexture = CreateTextureImpl(impl, 1, 1);
    UploadRegion(impl, impl.WhiteTexture, 0, 0, 1, 1, whitePixel, 4);
    return device;
}

VulkanDevice::~VulkanDevice() {
    if (P == nullptr || P->Device == VK_NULL_HANDLE) {
        return;
    }
    vkDeviceWaitIdle(P->Device);
    for (SwapImpl* swap : P->Swaps) {
        DestroySwapchainObjects(*P, swap);
        if (swap->Surface != VK_NULL_HANDLE) {
            vkDestroySurfaceKHR(P->Instance, swap->Surface, nullptr);
        }
        delete swap;
    }
    for (auto& [texture, ready] : P->RetiredTextures) {
        (void)ready;
        DestroyTextureImpl(*P, texture);
    }
    for (auto& [buffer, ready] : P->RetiredBuffers) {
        (void)ready;
        DestroyDynBuffer(P->Device, buffer);
    }
    for (TexImpl* texture : P->LiveTextures) {
        DestroyTextureImpl(*P, texture);
    }
    for (int i = 0; i < FRAMES_IN_FLIGHT; ++i) {
        DestroyDynBuffer(P->Device, P->VertexBuffers[i]);
        DestroyDynBuffer(P->Device, P->IndexBuffers[i]);
    }
    for (const auto& [format, bundle] : P->Bundles) {
        (void)format;
        vkDestroyPipeline(P->Device, bundle.Pipeline, nullptr);
        vkDestroyPipelineLayout(P->Device, bundle.Layout, nullptr);
        vkDestroyRenderPass(P->Device, bundle.RenderPass, nullptr);
    }
    for (int i = 0; i < FRAMES_IN_FLIGHT; ++i) {
        vkDestroySemaphore(P->Device, P->ImageAvailable[i], nullptr);
        vkDestroyFence(P->Device, P->Fences[i], nullptr);
    }
    vkDestroyCommandPool(P->Device, P->CommandPool, nullptr);
    vkDestroyDescriptorPool(P->Device, P->DescriptorPool, nullptr);
    vkDestroyDescriptorSetLayout(P->Device, P->DescriptorLayout, nullptr);
    vkDestroyDevice(P->Device, nullptr);
    vkDestroyInstance(P->Instance, nullptr);
}

rhi::RhiSwapchain* VulkanDevice::CreateSwapchain(void* nativeWindow, int width, int height) {
    auto* swap = new SwapImpl();
    auto* glfwWindow = static_cast<GLFWwindow*>(nativeWindow);
    if (glfwWindow == nullptr) {
        throw std::runtime_error("ModusUi Vulkan: swapchain needs a GLFW window");
    }
    VK_CHECK(glfwCreateWindowSurface(P->Instance, glfwWindow, nullptr, &swap->Surface));
    BuildSwapchain(*P, swap, width, height);
    P->Swaps.push_back(swap);
    return swap;
}

void VulkanDevice::DestroySwapchain(rhi::RhiSwapchain* swapchain) {
    auto* swap = static_cast<SwapImpl*>(swapchain);
    if (swap == nullptr) {
        return;
    }
    vkDeviceWaitIdle(P->Device);
    DestroySwapchainObjects(*P, swap);
    vkDestroySurfaceKHR(P->Instance, swap->Surface, nullptr);
    std::erase(P->Swaps, swap);
    delete swap;
}

rhi::RhiTexture* VulkanDevice::CreateTexture(const rhi::TextureDesc& desc) {
    TexImpl* texture = CreateTextureImpl(*P, desc.Width, desc.Height);
    if (desc.Pixels != nullptr && desc.Width > 0 && desc.Height > 0) {
        UploadRegion(*P, texture, 0, 0, desc.Width, desc.Height, desc.Pixels, desc.Channels);
    }
    return texture;
}

void VulkanDevice::UpdateTextureRegion(rhi::RhiTexture* texture, int x, int y, int width,
                                       int height, const void* pixels, int channels) {
    if (texture == nullptr || pixels == nullptr || width <= 0 || height <= 0) {
        return;
    }
    UploadRegion(*P, static_cast<TexImpl*>(texture), x, y, width, height, pixels, channels);
}

void VulkanDevice::DestroyTexture(rhi::RhiTexture* texture) {
    if (texture == nullptr) {
        return;
    }
    auto* tex = static_cast<TexImpl*>(texture);
    std::erase(P->LiveTextures, tex);
    P->RetiredTextures.emplace_back(tex, P->FrameCounter + FRAMES_IN_FLIGHT + 1);
}

bool VulkanDevice::BeginFrame(rhi::RhiSwapchain* swapchain) {
    VulkanDeviceImpl& impl = *P;
    auto* swap = static_cast<SwapImpl*>(swapchain);
    if (swap == nullptr || swap->W <= 0 || swap->H <= 0) {
        return false;
    }
    TickRetired(impl);
    if (swap->NeedsRecreate) {
        RecreateSwapchain(impl, swap);
    }
    const int slot = impl.CurrentSlot;
    VK_CHECK(vkWaitForFences(impl.Device, 1, &impl.Fences[slot], VK_TRUE, UINT64_MAX));
    const VkResult acquire =
        vkAcquireNextImageKHR(impl.Device, swap->Swapchain, UINT64_MAX, impl.ImageAvailable[slot],
                              VK_NULL_HANDLE, &swap->ImageIndex);
    if (acquire == VK_ERROR_OUT_OF_DATE_KHR) {
        RecreateSwapchain(impl, swap);
        return false;
    }
    if (acquire != VK_SUCCESS && acquire != VK_SUBOPTIMAL_KHR) {
        FailVk("vkAcquireNextImageKHR", acquire, __FILE__, __LINE__);
    }
    if (acquire == VK_SUBOPTIMAL_KHR) {
        swap->NeedsRecreate = true;
    }
    VK_CHECK(vkResetFences(impl.Device, 1, &impl.Fences[slot]));
    VkCommandBuffer cmd = impl.CommandBuffers[slot];
    VK_CHECK(vkResetCommandBuffer(cmd, 0));
    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    VK_CHECK(vkBeginCommandBuffer(cmd, &begin));

    PipelineBundle& bundle = GetBundle(impl, swap->Format);
    VkRenderPassBeginInfo passBegin{};
    passBegin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    passBegin.renderPass = bundle.RenderPass;
    passBegin.framebuffer = swap->Framebuffers[swap->ImageIndex];
    passBegin.renderArea = {{0, 0},
                            {static_cast<std::uint32_t>(swap->W),
                             static_cast<std::uint32_t>(swap->H)}};
    passBegin.clearValueCount = 1;
    VkClearValue clearValue{};
    clearValue.color = impl.ClearColor;
    passBegin.pClearValues = &clearValue;
    vkCmdBeginRenderPass(cmd, &passBegin, VK_SUBPASS_CONTENTS_INLINE);

    VkViewport viewport{0.0f, 0.0f, static_cast<float>(swap->W), static_cast<float>(swap->H),
                        0.0f, 1.0f};
    vkCmdSetViewport(cmd, 0, 1, &viewport);
    vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, bundle.Pipeline);
    const float size[2] = {static_cast<float>(swap->W), static_cast<float>(swap->H)};
    vkCmdPushConstants(cmd, bundle.Layout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(size), size);

    impl.VertexCursor[slot] = 0;
    impl.IndexCursor[slot] = 0;
    impl.ActiveSwap = swap;
    impl.FrameActive = true;
    return true;
}

void VulkanDevice::DrawBatch(std::span<const rhi::Vertex> vertices,
                             std::span<const std::uint32_t> indices, rhi::RhiTexture* texture,
                             Rect scissorPhysical) {
    VulkanDeviceImpl& impl = *P;
    if (!impl.FrameActive || vertices.empty() || indices.empty()) {
        return;
    }
    SwapImpl* swap = impl.ActiveSwap;
    const int slot = impl.CurrentSlot;
    const VkDeviceSize vertexBytes = vertices.size() * sizeof(rhi::Vertex);
    const VkDeviceSize indexBytes = indices.size() * sizeof(std::uint32_t);
    EnsureCapacity(impl, impl.VertexBuffers[slot], impl.VertexCursor[slot] + vertexBytes,
                   VK_BUFFER_USAGE_VERTEX_BUFFER_BIT);
    EnsureCapacity(impl, impl.IndexBuffers[slot], impl.IndexCursor[slot] + indexBytes,
                   VK_BUFFER_USAGE_INDEX_BUFFER_BIT);
    DynBuffer& vBuffer = impl.VertexBuffers[slot];
    DynBuffer& iBuffer = impl.IndexBuffers[slot];
    std::memcpy(static_cast<std::byte*>(vBuffer.Mapped) + impl.VertexCursor[slot], vertices.data(),
                vertexBytes);
    std::memcpy(static_cast<std::byte*>(iBuffer.Mapped) + impl.IndexCursor[slot], indices.data(),
                indexBytes);

    VkCommandBuffer cmd = impl.CommandBuffers[slot];
    TexImpl* tex = texture != nullptr ? static_cast<TexImpl*>(texture) : impl.WhiteTexture;
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS,
                            GetBundle(impl, swap->Format).Layout, 0, 1, &tex->Set, 0, nullptr);
    vkCmdBindVertexBuffers(cmd, 0, 1, &vBuffer.Buffer, &impl.VertexCursor[slot]);
    vkCmdBindIndexBuffer(cmd, iBuffer.Buffer, impl.IndexCursor[slot], VK_INDEX_TYPE_UINT32);

    const float x0 = std::clamp(scissorPhysical.X, 0.0f, static_cast<float>(swap->W));
    const float y0 = std::clamp(scissorPhysical.Y, 0.0f, static_cast<float>(swap->H));
    const float x1 = std::clamp(scissorPhysical.Right(), 0.0f, static_cast<float>(swap->W));
    const float y1 = std::clamp(scissorPhysical.Bottom(), 0.0f, static_cast<float>(swap->H));
    if (x1 <= x0 || y1 <= y0) {
        impl.VertexCursor[slot] += vertexBytes;
        impl.IndexCursor[slot] += indexBytes;
        return;
    }
    VkRect2D scissor{{static_cast<std::int32_t>(x0), static_cast<std::int32_t>(y0)},
                     {static_cast<std::uint32_t>(x1 - x0), static_cast<std::uint32_t>(y1 - y0)}};
    vkCmdSetScissor(cmd, 0, 1, &scissor);
    vkCmdDrawIndexed(cmd, static_cast<std::uint32_t>(indices.size()), 1, 0, 0, 0);
    impl.VertexCursor[slot] += vertexBytes;
    impl.IndexCursor[slot] += indexBytes;
}

void VulkanDevice::EndFrame() {
    VulkanDeviceImpl& impl = *P;
    if (!impl.FrameActive || impl.ActiveSwap == nullptr) {
        return;
    }
    SwapImpl* swap = impl.ActiveSwap;
    const int slot = impl.CurrentSlot;
    VkCommandBuffer cmd = impl.CommandBuffers[slot];
    vkCmdEndRenderPass(cmd);
    VK_CHECK(vkEndCommandBuffer(cmd));

    VkPipelineStageFlags waitStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    VkSubmitInfo submit{};
    submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submit.waitSemaphoreCount = 1;
    submit.pWaitSemaphores = &impl.ImageAvailable[slot];
    submit.pWaitDstStageMask = &waitStage;
    submit.commandBufferCount = 1;
    submit.pCommandBuffers = &cmd;
    const VkSemaphore renderFinished = swap->RenderFinished[swap->ImageIndex];
    submit.signalSemaphoreCount = 1;
    submit.pSignalSemaphores = &renderFinished;
    VK_CHECK(vkQueueSubmit(impl.Queue, 1, &submit, impl.Fences[slot]));

    VkPresentInfoKHR present{};
    present.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    present.waitSemaphoreCount = 1;
    present.pWaitSemaphores = &renderFinished;
    present.swapchainCount = 1;
    present.pSwapchains = &swap->Swapchain;
    present.pImageIndices = &swap->ImageIndex;
    const VkResult result = vkQueuePresentKHR(impl.Queue, &present);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR) {
        swap->NeedsRecreate = true;
    } else if (result != VK_SUCCESS) {
        FailVk("vkQueuePresentKHR", result, __FILE__, __LINE__);
    }
    ++impl.FrameCounter;
    impl.CurrentSlot = (impl.CurrentSlot + 1) % FRAMES_IN_FLIGHT;
    impl.FrameActive = false;
    impl.ActiveSwap = nullptr;
}

std::uint64_t VulkanDevice::FrameIndexValue() const { return P->FrameCounter; }
std::uint64_t VulkanDevice::FrameIndex() const { return P->FrameCounter; }

std::size_t VulkanDevice::GpuLiveBytes() const {
    std::size_t bytes = 0;
    for (const TexImpl* tex : P->LiveTextures) {
        bytes += tex->GpuBytes();
    }
    for (const SwapImpl* swap : P->Swaps) {
        bytes += static_cast<std::size_t>(swap->W) * swap->H * 4 * swap->Images.size();
    }
    for (int i = 0; i < FRAMES_IN_FLIGHT; ++i) {
        bytes += static_cast<std::size_t>(P->VertexBuffers[i].Capacity +
                                          P->IndexBuffers[i].Capacity);
    }
    return bytes;
}

std::size_t VulkanDevice::GpuPendingBytes() const {
    std::size_t bytes = 0;
    for (const auto& [tex, ready] : P->RetiredTextures) {
        (void)ready;
        bytes += tex->GpuBytes();
    }
    return bytes;
}

rhi::Backend VulkanDevice::GetBackend() const { return rhi::Backend::Vulkan; }

void VulkanDevice::SetClearColor(Color color) {
    P->ClearColor = {{color.R, color.G, color.B, color.A}};
}

} // namespace modusui::rendering
