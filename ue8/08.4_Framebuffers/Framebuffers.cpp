//
// Created by tomnir on 08.12.26.
//
#include "Framebuffers.hpp"

#include <stdexcept>

// create framebuffer objects for all images in the swap chain
// - framebuffers have to match configuration of _renderPass
//   (i.e. one color attachment and one depth attachment)
// - use the image view from _swapChain
// - use the image view from _depthBuffer
void Framebuffers::create()
{
    for (size_t i = 0; i < _swapChain->getImageCount(); ++i)
    {
        std::vector<VkImageView> views {};
        views.push_back(_swapChain->getImageView(i));
        views.push_back(_depthBuffer->getImageView());
        auto extent = _swapChain->getExtent();
        VkFramebufferCreateInfo framebufferCI {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .pNext = nullptr,
            .flags = 0,
            .renderPass = _renderPass,
            .attachmentCount = static_cast<uint32_t>(views.size()),
            .pAttachments = views.data(),
            .width = extent.width,
            .height = extent.height,
            .layers = 1
        };

        VkFramebuffer currentBuffer {};
        if (vkCreateFramebuffer(_device, &framebufferCI, nullptr, &currentBuffer) != VK_SUCCESS)
        {
            throw std::runtime_error("Error creating framebuffer");
        }
        _framebuffers.push_back(currentBuffer);
    }
}

// destroy all framebuffer objects
void Framebuffers::cleanup()
{
    for (auto& fb : _framebuffers)
    {
        vkDestroyFramebuffer(_device, fb, nullptr);
    }
}