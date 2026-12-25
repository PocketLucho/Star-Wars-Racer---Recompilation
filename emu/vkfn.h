/* The Vulkan entry points of render_vk.c, taken from the program's instance and device (no library is linked). */
#pragma once
#ifndef VK_NO_PROTOTYPES
#define VK_NO_PROTOTYPES
#endif
#include <vulkan/vulkan.h>
#define HKVK_INSTANCE(X) X(vkGetPhysicalDeviceMemoryProperties) X(vkGetPhysicalDeviceProperties)
#define HKVK_DEVICE(X) \
    X(vkAllocateCommandBuffers) X(vkAllocateDescriptorSets) X(vkAllocateMemory) X(vkBeginCommandBuffer) X(vkBindBufferMemory) \
    X(vkBindImageMemory) X(vkCmdBeginRenderPass) X(vkCmdBindDescriptorSets) X(vkCmdBindPipeline) X(vkCmdBindVertexBuffers) \
    X(vkCmdClearAttachments) X(vkCmdCopyBufferToImage) X(vkCmdCopyImage) X(vkCmdDraw) X(vkCmdEndRenderPass) \
    X(vkCmdPipelineBarrier) X(vkCmdPushConstants) X(vkCmdSetScissor) X(vkCmdSetViewport) X(vkCreateBuffer) \
    X(vkCreateCommandPool) X(vkCreateDescriptorPool) X(vkCreateDescriptorSetLayout) X(vkCreateFence) X(vkCreateFramebuffer) \
    X(vkCreateGraphicsPipelines) X(vkCreateImage) X(vkCreateImageView) X(vkCreatePipelineLayout) X(vkCreateRenderPass) \
    X(vkCreateSampler) X(vkCreateShaderModule) X(vkDestroyBuffer) X(vkDestroyCommandPool) X(vkDestroyDescriptorPool) \
    X(vkDestroyDescriptorSetLayout) X(vkDestroyFence) X(vkDestroyFramebuffer) X(vkDestroyImage) X(vkDestroyImageView) \
    X(vkDestroyPipeline) X(vkDestroyPipelineLayout) X(vkDestroyRenderPass) X(vkDestroySampler) X(vkDestroyShaderModule) \
    X(vkDeviceWaitIdle) X(vkEndCommandBuffer) X(vkFreeMemory) X(vkGetBufferMemoryRequirements) X(vkGetImageMemoryRequirements) \
    X(vkMapMemory) X(vkQueueSubmit) X(vkResetCommandBuffer) X(vkResetFences) X(vkUpdateDescriptorSets) \
    X(vkWaitForFences)
#define X(f) static PFN_##f f;
HKVK_INSTANCE(X) HKVK_DEVICE(X)
#undef X
static int hkvk_load(void *gipa, void *instance, void *device) {
    PFN_vkGetInstanceProcAddr gi = (PFN_vkGetInstanceProcAddr)gipa;
    PFN_vkGetDeviceProcAddr gd = gi ? (PFN_vkGetDeviceProcAddr)gi((VkInstance)instance, "vkGetDeviceProcAddr") : 0;
    if (!gd) return 0;
#define X(f) if (!(f = (PFN_##f)gi((VkInstance)instance, #f))) return 0;
    HKVK_INSTANCE(X)
#undef X
#define X(f) if (!(f = (PFN_##f)gd((VkDevice)device, #f))) return 0;
    HKVK_DEVICE(X)
#undef X
    return 1;
}
