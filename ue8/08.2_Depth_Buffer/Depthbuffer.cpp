//
// Created by tomnir on 03.12.26.
//
#include "Depthbuffer.hpp"
#include <stdexcept>
#include <vector>

#include "VulkanUtils.hpp"

// create depth image with memory
// - find suitable format for depth image
//   - Use vkGetPhysicalDeviceFormatProperties to check, if one of the
//     following formats can be uses as depth-stencil attachment:
//     VK_FORMAT_D32_SFLOAT,
//     VK_FORMAT_D32_SFLOAT_S8_UINT,
//     VK_FORMAT_D24_UNORM_S8_UINT
//   - save format in member variable _depthImageFormat
//   - throw error if none of the formats can be used
// - create depth image
//   - sharing mode can be "exclusive" (only used by graphics queue)
//   - extent has to be the same as for the swap chain images
//   - save image to _depthImage
// - allocate memory for depth image
//   - memory should be "device local"
//   - save memory object in _depthImageMemory
// - bind image memory to image
void DepthBuffer::createDepthImage(VkExtent2D extent)
{
    std::vector<VkFormat> desiredFormats {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D32_SFLOAT_S8_UINT,
        VK_FORMAT_D24_UNORM_S8_UINT};
    bool found {false};
    for (auto& format : desiredFormats)
    {
        VkFormatProperties currentFormatProperties {};
        vkGetPhysicalDeviceFormatProperties(_physicalDevice, format, &currentFormatProperties);
        if ((currentFormatProperties.optimalTilingFeatures & VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT) != 0x0)
        {
            _depthImageFormat = format;
            found = true;
            break;
        }
    }
    if (!found) throw std::runtime_error("Failed to find depth image format");
    VkImageCreateInfo depthImageCI {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = _depthImageFormat,
        .extent = {extent.width, extent.height, 1},
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .tiling = VK_IMAGE_TILING_OPTIMAL,
        .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .queueFamilyIndexCount = 0,
        .pQueueFamilyIndices = nullptr,
        .initialLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
    };
    if (vkCreateImage(_device, &depthImageCI, nullptr, &_depthImage) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating depth image");
    }

    VkPhysicalDeviceMemoryProperties pdMemoryProperties {};
    vkGetPhysicalDeviceMemoryProperties(_physicalDevice, &pdMemoryProperties);

    VkMemoryRequirements depthImageMemRequirements {};
    vkGetImageMemoryRequirements(_device, _depthImage, &depthImageMemRequirements);

    VkMemoryPropertyFlags desiredFlags {VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT};

    auto memoryIndex = VulkanUtils::chooseMemoryType(pdMemoryProperties, depthImageMemRequirements, desiredFlags);

    VkMemoryAllocateInfo depthImageMemoryAI {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .pNext = nullptr,
        .allocationSize = depthImageMemRequirements.size,
        .memoryTypeIndex = memoryIndex
    };

    if (vkAllocateMemory(_device, &depthImageMemoryAI, nullptr, &_depthImageMemory) != VK_SUCCESS)
    {
        throw std::runtime_error("Error allocating depth image memory");
    }

    if (vkBindImageMemory(_device, _depthImage, _depthImageMemory, 0) != VK_SUCCESS)
    {
        throw std::runtime_error("Error binding depth image memory");
    }
}

// create view for depth image
// - use depth aspect for aspect mask
void DepthBuffer::createDepthImageView()
{
    VkImageSubresourceRange depthImageViewSrRange {
        .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
        .baseMipLevel = 0,
        .levelCount = 1,
        .baseArrayLayer = 0,
        .layerCount = 1
    };
    VkImageViewCreateInfo depthImageViewCI {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .image = _depthImage,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = _depthImageFormat,
        .components = {},
        .subresourceRange = depthImageViewSrRange
    };
    if (vkCreateImageView(_device, &depthImageViewCI, nullptr, &_depthImageView) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating depth image view");
    }

}

// destroy the image view for the depth image
// destroy the depth image
// free memory used for depth image
void DepthBuffer::cleanupDepthRessources()
{
    vkDestroyImageView(_device, _depthImageView, nullptr);
    vkDestroyImage(_device, _depthImage, nullptr);
    vkFreeMemory(_device, _depthImageMemory, nullptr);
}