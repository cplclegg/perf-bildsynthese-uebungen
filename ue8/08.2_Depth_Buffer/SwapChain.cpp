//
// Created by tomnir on 27.11.26.
//
#include "SwapChain.hpp"

#include <iostream>
#include <optional>
#include <stdexcept>
#define TIMEOUT 5000000000
// create a new swap chain and get all images
// - query formats, present modes and capabilites from surface
// - choose a surface format with VK_FORMAT_B8G8R8A8_SRGB and
//   VK_COLOR_SPACE_SRGB_NONLINEAR_KHR, or just select the first
//   from the list
// - set _imageFormat to the selected surface format
// - choose present mode mailbox if available, otherwise choose
//   present mode FIFO
// - choose the image extent and set member variable _extent accordingly:
//   - if available set _extent to capabilities.currentExtent
//   - otherwise get extent from surface, but also consider
//     capabilities.minImageExtent and capabilities.maxImageExtent
// - choose an image count of capabilities.minImageCount + 1
//   but also consider capabilities.maxImageCount
// - choose an image sharing mode
//   - if graphics and presentation queue family indices are the same,
//     sharing mode can be "exclusive"
//   - otherwise the sharing mode has to be "concurrent" and the queue
//     queue family indices have to be set in the create info
// - create the swap chain and save it to member variable _swapChain
// - get all swap chain images and save them to _images
void SwapChain::create()
{
    // create a new swap chain and get all images
    // - query formats, present modes and capabilites from surface OK
    // - choose a surface format with VK_FORMAT_B8G8R8A8_SRGB and OK
    //   VK_COLOR_SPACE_SRGB_NONLINEAR_KHR, or just select the first
    //   from the list OK
    //std::optional<VkSurfaceCapabilitiesKHR> caps = _surface->queryCapabilities(_physicalDevice);

    auto capabilities = _surface->queryCapabilities(_physicalDevice);
    const auto formats = _surface->queryFormats(_physicalDevice);
    const auto presentModes = _surface->queryPresentModes(_physicalDevice);

    int formatIndex {0};
    for (size_t i = 0; i<formats.size(); ++i)
    {
        auto format = formats.at(i);
        if (format.format == VK_FORMAT_B8G8R8A8_SRGB && format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            formatIndex = i;
            break;
        }
    }
    // - set _imageFormat to the selected surface format
    _imageFormat = formats.at(formatIndex).format;
    auto colorSpace = formats.at(formatIndex).colorSpace;
    // - choose present mode mailbox if available, otherwise choose
    //   present mode FIFO
    int presentModeIndex {-1};
    VkPresentModeKHR presentMode = VK_PRESENT_MODE_FIFO_KHR;
    for (size_t j = 0; j<presentModes.size(); ++j)
    {
        if (presentModes.at(j) == VK_PRESENT_MODE_MAILBOX_KHR)
        {
            presentModeIndex = j;
        }
    }
    if (presentModeIndex != -1) presentMode = presentModes.at(presentModeIndex);

    // - choose the image extent and set member variable _extent accordingly:
    //   - if available set _extent to capabilities.currentExtent
    //   - otherwise get extent from surface, but also consider
    //     capabilities.minImageExtent and capabilities.maxImageExtent
    // - choose an image count of capabilities.minImageCount + 1
    //   but also consider capabilities.maxImageCount
    uint32_t imageCount {0};

    _extent = _surface->getExtent();
    imageCount = capabilities.minImageCount+1;
    std::cout << "Image count from capabilities: " << imageCount << std::endl;

    VkSharingMode sharingMode = _graphicsQueueFamilyIndex == _presentQueueFamilyIndex ? VK_SHARING_MODE_EXCLUSIVE : VK_SHARING_MODE_CONCURRENT;
    std::vector<uint32_t> queueFamilyIndices {_graphicsQueueFamilyIndex, _presentQueueFamilyIndex};
    // - choose an image sharing mode
    //   - if graphics and presentation queue family indices are the same,
    //     sharing mode can be "exclusive"
    //   - otherwise the sharing mode has to be "concurrent" and the queue
    //     queue family indices have to be set in the create info

    VkSwapchainCreateInfoKHR swapchainCI {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .pNext = nullptr,
        .flags = 0,
        .surface = _surface->getSurface(),
        .minImageCount = imageCount,
        .imageFormat = _imageFormat,
        .imageColorSpace = colorSpace,
        .imageExtent = _extent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
        .imageSharingMode = sharingMode,
        .queueFamilyIndexCount = static_cast<uint32_t>(queueFamilyIndices.size()),
        .pQueueFamilyIndices = queueFamilyIndices.data(),
        .preTransform = VK_SURFACE_TRANSFORM_IDENTITY_BIT_KHR,
        .compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR,
        .presentMode = presentMode,
        .clipped = VK_TRUE,
        .oldSwapchain = VK_NULL_HANDLE
    };
    // - create the swap chain and save it to member variable _swapChain
    // - get all swap chain images and save them to _images
    auto res = vkCreateSwapchainKHR(_device, &swapchainCI, nullptr, &_swapChain);
    if (res != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating swapchain");
    }
    std::cout << res << "\n";
    uint32_t swapchainImageCount {};
    vkGetSwapchainImagesKHR(_device, _swapChain, &swapchainImageCount, nullptr);
    _images.resize(swapchainImageCount);
    std::cout << "SC image count: " << swapchainImageCount << std::endl;
    if (vkGetSwapchainImagesKHR(_device, _swapChain, &swapchainImageCount, _images.data()) != VK_SUCCESS)
    {
        throw std::runtime_error("Error acquiring swapchain images");
    }

}

// destroy the swap chain
void SwapChain::cleanup()
{
    std::cout << "cleanup entered" << std::endl;
    vkDestroySwapchainKHR(_device, _swapChain, nullptr);
}

// create image views for all swapchain images
void SwapChain::createImageViews()
{
    // set up component mapping
    VkComponentMapping swizzle {};
    // set up SR range
    VkImageSubresourceRange srRange {
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
        .baseMipLevel = 0,
        .levelCount = 1,
        .baseArrayLayer = 0,
        .layerCount = 1
    };
    // prepare image view CI with data known in advance
    VkImageViewCreateInfo imageViewCI {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .image = VK_NULL_HANDLE, // will be replaced by actual handles in loop
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = _imageFormat,
        .components = swizzle,
        .subresourceRange = srRange,
    };
    // loop over swapchain images, set current in view CI, create view foreach, push it back into view vector
    for (auto& image : _images)
    {
        imageViewCI.image = image;
        VkImageView currentImageView {};
        if (vkCreateImageView(_device, &imageViewCI, nullptr, &currentImageView) != VK_SUCCESS)
        {
            throw std::runtime_error("Error creating swapchain image view");
        }
        _swapChainImageViews.push_back(currentImageView);
    }
}

// create semaphores for all swapchain images
void SwapChain::createSemaphores()
{
    VkSemaphoreCreateInfo semaphoreCI {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0
    };
    for (auto& image : _images)
    {
        VkSemaphore currentSemaphore {};
        if (vkCreateSemaphore(_device, &semaphoreCI, nullptr, &currentSemaphore) != VK_SUCCESS)
        {
            throw std::runtime_error("Error creating presentation semaphore");
        }
        _presentationSemaphores.push_back(currentSemaphore);
    }
}

// destroy the image views for the swap chain
void SwapChain::cleanupImageViews()
{
    for (auto& view : _swapChainImageViews)
    {
        vkDestroyImageView(_device, view, nullptr);
    }
    _swapChainImageViews.clear();
}

// destroy the semaphores
void SwapChain::cleanupSemaphores()
{
    for (auto& semaphore : _presentationSemaphores)
    {
        vkDestroySemaphore(_device, semaphore, nullptr);
    }
    _presentationSemaphores.clear();
}

// acquire the next image of the swap chain
// call vkAcquireNextImageKHR
// return the image index
// throw error if the result is not "success" or "suboptimal"
uint32_t SwapChain::acquireNextImage(VkSemaphore semaphore, VkFence fence)
{
    uint32_t index {};
    auto result = vkAcquireNextImageKHR(_device, _swapChain, TIMEOUT, semaphore, fence, &index);
    if (!(result == VK_SUCCESS || result == VK_SUBOPTIMAL_KHR))
    {
        throw std::runtime_error("Failed acquiring swapchain image");
    }
    return index;
}

// present the image with index imageIndex
// call vkQueuePresentKHR
// wait for the images semaphore
// return true, if result is "error out of date" or "suboptimal"
// else if the result is not "success" throw error,
// else return false
// (return value indicates, if swap chain has to be recreated)
bool SwapChain::presentImage(uint32_t imageIndex)
{

    VkPresentInfoKHR presentInfoKHR {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .pNext = nullptr,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = _presentationSemaphores.data()+imageIndex,
        .swapchainCount = 1,
        .pSwapchains = &_swapChain,
        .pImageIndices = &imageIndex,
        .pResults = nullptr
    };

    auto result = vkQueuePresentKHR(_presentQueue, &presentInfoKHR);
    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR)
    {
        return true;
    }
    if (result != VK_SUCCESS)
    {
        throw std::runtime_error("Error presenting image");
    }
    return false;
}