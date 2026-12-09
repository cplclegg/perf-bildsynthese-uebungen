//
// Created by tomnir on 08.12.26.
//
#include "Frame.hpp"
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
            .size = 3*sizeof(glm::mat4),
            .usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
            .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
            .queueFamilyIndexCount = 0,
            .pQueueFamilyIndices = nullptr
        };

        if (vkCreateBuffer(_device, &uboCI, nullptr, _uniformBuffer) != VK_SUCCESS)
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

        if (vkMapMemory(_device, _uniformBufferMemory, 0, 3*sizeof(glm::mat4), 0, reinterpret_cast<void**>(&_uniformBufferMapped)) != VK_SUCCESS)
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

    // create the objects needed for synchronization
    // - create a semaphore for rendering
    //   - use _renderSemaphore to store the semaphore
    // - create a fence to synchronize with device
    //   - create the fence signaled
    //   - use _inFlightFence to store the fence
    void Frame::createSyncObjects()
    {
        VkSemaphoreCreateInfo semaphoreCI {
            .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0
        };
        if (vkCreateSemaphore(_device, &semaphoreCI, nullptr, &_renderSemaphore) != VK_SUCCESS)
        {
            throw std::runtime_error("Error creating render semaphore");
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
        vkWaitForFences(_device, 1, &_inFlightFence, VK_TRUE, TIMEOUT);
    }

    // update _descriptorSet
    // - write _uniformBuffer to binding 0
    //   - descriptor type is "uniform buffer"
    // - write the image view and sampler from the scene object to binding 1
    //   - image layout is "shader read-only optimal"
    //   - descriptor type is "combined image sampler"
    void Frame::updateDescriptorSet(Scene* scene)
    {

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

    }

    // record the command buffer _commandBuffer
    // - reset the command buffer
    // - begin recording (call vkBeginCommandBuffer)
    // - begin a render pass
    //   - get render pass by calling scene->getRenderPass()
    //   - get framebuffer by calling _framebuffers->getFramebuffer(imageIndex)
    // - bind graphics pipeline
    //   - get pipeline by calling scene->getPipeline()
    // - set viewport
    // - set scissor
    // - bind descriptor set _descriptorSet
    //   - get pipeline layout by calling scene->getPipelineLayout()
    // - bind vertex buffer
    //   - get vertex buffer by calling scene->getVertexBuffer()
    // - draw
    //   - get vertex count by calling scene->getVertexCount()
    // - end render pass
    // - end recording (call vkEndCommandBuffer)
    void Frame::recordCommandBuffer(Scene* scene, uint32_t imageIndex)
    {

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

    }