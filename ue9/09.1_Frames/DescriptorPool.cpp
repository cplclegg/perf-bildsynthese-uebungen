//
// Created by tomnir on 08.12.26.
//
#include "DescriptorPool.hpp"

#include <stdexcept>
#include <vector>

// create a descritor pool
// - the number of uniform buffers is given by framesInFlight
// - the number of combined image samplers is also given by framesInFlight
void DescriptorPool::createDescriptorPool(uint32_t framesInFlight)
{
    std::vector<VkDescriptorPoolSize> poolSizes {};

    poolSizes.emplace_back(VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, framesInFlight);
    poolSizes.emplace_back(VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, framesInFlight);

    VkDescriptorPoolCreateInfo descriptorPoolCI {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .maxSets = framesInFlight,
        .poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
        .pPoolSizes = poolSizes.data()
    };
    if (vkCreateDescriptorPool(_device, &descriptorPoolCI, nullptr, &_descriptorPool) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating descriptor pool");
    }
}

// destroy the descriptor pool
void DescriptorPool::destroyDescriptorPool()
{
    vkDestroyDescriptorPool(_device, _descriptorPool, nullptr);
    _descriptorPool = VK_NULL_HANDLE;
}