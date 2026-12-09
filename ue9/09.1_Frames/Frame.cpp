//
// Created by tomnir on 08.12.26.
//
#include "Frame.hpp"

#include <cstring>
#include <iostream>
#include <glm/ext/matrix_clip_space.hpp>
#include <glm/ext/matrix_transform.hpp>

#include "VulkanUtils.hpp"

#define TIMEOUT 5000000000


void Frame::createUniformBuffer()
{
    // create a buffer for UniformBufferObject
    // - create the buffer object
    //   - use _uniformBuffer to store the buffer object
    //   - size of UniformBufferObject
    //   - usage as uniform buffer)

    VkBufferCreateInfo uboCI {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .size = sizeof(UniformBufferObject),
        .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = nullptr
    };

    if (vkCreateBuffer(_device, &uboCI, nullptr, &_uniformBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating uniform buffer");
    }

    // - allocate memory for buffer
    //   - use _uniformBufferMemory to store the memory object
    //   - memory has to be host visible and should be host coherent

    VkMemoryRequirements bufferMemReqs;
    vkGetBufferMemoryRequirements(_device, _uniformBuffer, &bufferMemReqs);

    VkPhysicalDeviceMemoryProperties pdMemProps;
    vkGetPhysicalDeviceMemoryProperties(_physicalDevice, &pdMemProps);

    VkMemoryPropertyFlags flags = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;

    auto index = VulkanUtils::chooseMemoryType(pdMemProps, bufferMemReqs, flags);

    VkMemoryAllocateInfo memoryAI {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = nullptr,
        .allocationSize = bufferMemReqs.size,
        .memoryTypeIndex = index
    };

    if (vkAllocateMemory(_device, &memoryAI, nullptr, &_uniformBufferMemory) != VK_SUCCESS)
    {
        throw std::runtime_error("Error allocating uniform buffer memory");
    }

    // - bind memory to buffer

    if (vkBindBufferMemory(_device, _uniformBuffer, _uniformBufferMemory, 0) != VK_SUCCESS)
    {
        throw std::runtime_error("Error binding uniform buffer memory");
    }

    // - map memory
    //   - use _uniformBufferMapped with static_cast to store the pointer

    if (vkMapMemory(_device, _uniformBufferMemory, 0, sizeof(UniformBufferObject), 0, reinterpret_cast<void**>(&_uniformBufferMapped)) != VK_SUCCESS)
    {
        throw std::runtime_error("Error mapping uniform buffer memory");
    }

}

// allocate a descriptor set
// - use _descriptorSet to store the descriptor set
void Frame::allocateDescriptorSet(VkDescriptorSetLayout descriptorSetLayout, VkDescriptorPool descriptorPool)
{
    VkDescriptorSetAllocateInfo descriptorSetAI {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .pNext = nullptr,
        .descriptorPool = descriptorPool,
        .descriptorSetCount = 1,
        .pSetLayouts = &descriptorSetLayout
    };
    if (vkAllocateDescriptorSets(_device, &descriptorSetAI, &_descriptorSet) != VK_SUCCESS)
    {
        throw std::runtime_error("Error allocating descriptor set");
    }
}

// allocate a command buffer
// - use _commandBuffer to store the command buffer
void Frame::allocateCommandBuffer(VkCommandPool commandPool)
{
    VkCommandBufferAllocateInfo cmdBufferAI {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .pNext = nullptr,
        .commandPool = commandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };
    if (vkAllocateCommandBuffers(_device, &cmdBufferAI, &_commandBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error("Error allocating command buffer");
    }
}



void Frame::createSyncObjects()
{
    // create the objects needed for synchronization
    // - create a semaphore for rendering
    //   - use _renderSemaphore to store the semaphore
    VkSemaphoreCreateInfo semaphoreCI {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0
    };
    if (vkCreateSemaphore(_device, &semaphoreCI, nullptr, &_renderSemaphore) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating render semaphore");
    }
    // - create a fence to synchronize with device
    //   - create the fence signaled
    //   - use _inFlightFence to store the fence
    VkFenceCreateInfo fenceCI {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .pNext = nullptr,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT
    };
    if (vkCreateFence(_device, &fenceCI, nullptr, &_inFlightFence) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating inflight fencce");
    }
}

// destroy all created objects
// - destroy _uniformBuffer
// - free _uniformBufferMemory
// - destroy _renderSemaphore
// - destroy _inFlightFence
void Frame::cleanup()
{
    vkDestroyBuffer(_device, _uniformBuffer, nullptr);
    vkFreeMemory(_device, _uniformBufferMemory, nullptr);
    vkDestroySemaphore(_device, _renderSemaphore, nullptr);
    vkDestroyFence(_device, _inFlightFence, nullptr);
}

// wait for _inFlightFence
void Frame::waitForFence()
{
    auto result = vkWaitForFences(_device, 1, &_inFlightFence, VK_TRUE, TIMEOUT);
    if (result != VK_SUCCESS) throw std::runtime_error("Fence result not VK_SUCCESS");
}

// update _descriptorSet
// - write _uniformBuffer to binding 0
//   - descriptor type is "uniform buffer"
// - write the image view and sampler from the scene object to binding 1
//   - image layout is "shader read-only optimal"
//   - descriptor type is "combined image sampler"
void Frame::updateDescriptorSet(Scene* scene)
{

    std::vector<VkWriteDescriptorSet> writes {};

    VkDescriptorBufferInfo uboInfo {
        .buffer = _uniformBuffer,
        .offset = 0,
        .range = VK_WHOLE_SIZE
    };

    VkWriteDescriptorSet uboWrite {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .pNext = nullptr,
        .dstSet = _descriptorSet,
        .dstBinding = 0,
        .dstArrayElement = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .pImageInfo = nullptr,
        .pBufferInfo = &uboInfo,
        .pTexelBufferView = nullptr
    };
    writes.push_back(uboWrite);

    VkDescriptorImageInfo imageInfo {
        .sampler = scene->getSampler(),
        .imageView = scene->getImageView(),
        .imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
    };

    VkWriteDescriptorSet imageWrite {
        .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
        .pNext = nullptr,
        .dstSet = _descriptorSet,
        .dstBinding = 1,
        .dstArrayElement = 0,
        .descriptorCount = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .pImageInfo = &imageInfo,
        .pBufferInfo = nullptr,
        .pTexelBufferView = nullptr
    };
    writes.push_back(imageWrite);

    vkUpdateDescriptorSets(
        _device,
        static_cast<uint32_t>(writes.size()),
        writes.data(),
        0,
        nullptr);

}

// update the uniform buffer
// - use _uniformBufferMapped to write to the buffer
// - rotate the object in the model matrix
//   (animation time could be obtained by calling glfwGetTime())
// - set a view matrix such that the object is visible
// - use glm::perspectiveFovRH_ZO(...) to set the projection matrix
//   (do not forget to proj[1][1] *= -1)
void Frame::updateUniformBuffer()
{
    const auto [width, height] = _swapChain->getExtent();
    const auto time = static_cast<float>(glfwGetTime());

    UniformBufferObject ubo{};
    ubo.model = glm::rotate(glm::mat4(1.0f), time * glm::radians(30.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    ubo.model = glm::rotate(ubo.model, time * glm::radians(50.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    ubo.view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -10.0f));
    ubo.proj = glm::perspectiveFovRH_ZO(glm::radians(45.0f), (float) width, (float) height, 0.1f, 100.0f);
    ubo.proj[1][1] *= -1;

    std::memcpy(_uniformBufferMapped, &ubo, sizeof(ubo));
}

// record the command buffer _commandBuffer

void Frame::recordCommandBuffer(Scene* scene, uint32_t imageIndex)
{
    // - reset the command buffer
    if (vkResetCommandBuffer(_commandBuffer, 0) != VK_SUCCESS)
    {
        throw std::runtime_error("Error resetting command buffer");
    }

    // - begin recording (call vkBeginCommandBuffer)

    VkCommandBufferBeginInfo cmdBufferBI {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .pNext = nullptr,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
        .pInheritanceInfo = nullptr
    };
    if (vkBeginCommandBuffer(_commandBuffer, &cmdBufferBI) != VK_SUCCESS)
    {
        throw std::runtime_error("Error beginning command buffer");
    }

    // - begin a render pass
    //   - get render pass by calling scene->getRenderPass()
    //   - get framebuffer by calling _framebuffers->getFramebuffer(imageIndex)
    std::vector<VkClearValue> clearValues {};
    VkClearValue clearColor {
        .color = {0, 0, 0, 1}
    };
    clearValues.push_back(clearColor);
    VkClearValue clearDepthStencil {
        .depthStencil = {1.0f, 0}
    };
    clearValues.push_back(clearDepthStencil);

    const auto extent = _swapChain->getExtent();

    VkRenderPassBeginInfo renderpassBI {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .pNext = nullptr,
        .renderPass = scene->getRenderPass(),
        .framebuffer = _framebuffers->getFramebuffer(imageIndex),
        .renderArea = {0, 0, extent},
        .clearValueCount = static_cast<uint32_t>(clearValues.size()),
        .pClearValues = clearValues.data()
    };

    vkCmdBeginRenderPass(_commandBuffer, &renderpassBI, VK_SUBPASS_CONTENTS_INLINE);

    // - bind graphics pipeline
    //   - get pipeline by calling scene->getPipeline()
    vkCmdBindPipeline(_commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, scene->getPipeline());

    // - set viewport
    const VkViewport viewport {
        .x = 0.0f,
        .y = 0.0f,
        .width = static_cast<float>(extent.width),
        .height = static_cast<float>(extent.height),
        .minDepth = 0.0f,
        .maxDepth = 1.0f
    };
    vkCmdSetViewport(_commandBuffer, 0, 1, &viewport);

    // - set scissor
    VkRect2D scissor {
        .offset = {0, 0},
        .extent = extent
    };
    vkCmdSetScissor(_commandBuffer, 0, 1, &scissor);

    // - bind descriptor set _descriptorSet
    //   - get pipeline layout by calling scene->getPipelineLayout()
    vkCmdBindDescriptorSets(
        _commandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        scene->getPipelineLayout(),
        0,
        1,
        &_descriptorSet,
        0,
        nullptr);

    // - bind vertex buffer
    //   - get vertex buffer by calling scene->getVertexBuffer()
    auto vertexBuffer = scene->getVertexBuffer();
    const VkDeviceSize offset = 0;
    vkCmdBindVertexBuffers(_commandBuffer, 0, 1, &vertexBuffer, &offset);

    // - draw
    //   - get vertex count by calling scene->getVertexCount()
    auto vertexCount = scene->getVertexCount();
    vkCmdDraw(_commandBuffer, vertexCount, 1, 0, 0);
    // - end render pass
    vkCmdEndRenderPass(_commandBuffer);
    // - end recording (call vkEndCommandBuffer)
    if (vkEndCommandBuffer(_commandBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error("Error ending command buffer");
    }
}


// submit the command buffer to the graphics queue
// - reset _inFlightFence before using it as fence
// - use _swapChain->getPresentationSemaphore(imageIndex) as signal semaphore
// - use _renderSemaphore as wait semaphore (wait at "top of pipe" stage)
// - use _commandBuffer as command buffer
// - use _graphics queue as queue
// - call vkQueueSubmit
void Frame::submitCommandBuffer(uint32_t imageIndex)
{
    VkPipelineStageFlags stageFlags = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
    auto presentationSemaphore = _swapChain->getPresentationSemaphore(imageIndex);
    VkSubmitInfo submitInfo {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .pNext = nullptr,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &_renderSemaphore,
        .pWaitDstStageMask = &stageFlags,
        .commandBufferCount = 1,
        .pCommandBuffers = &_commandBuffer,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &presentationSemaphore
    };
    if (vkResetFences(_device, 1, &_inFlightFence) != VK_SUCCESS)
    {
        throw std::runtime_error("Error resetting inflight fence");
    };
    if (vkQueueSubmit(_graphicsQueue, 1, &submitInfo, _inFlightFence) != VK_SUCCESS)
    {
        throw std::runtime_error("Error submitting command buffer to graphics queue");
    }
}