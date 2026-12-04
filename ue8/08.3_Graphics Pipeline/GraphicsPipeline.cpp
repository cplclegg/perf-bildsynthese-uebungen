//
// Created by tomnir on 04.12.26.
//
#include "GraphicsPipeline.hpp"

// create a render pass object
// - with one color and one depth attachment
// - with one subpass
// - subpass depends on external subpass (srcSubpass = VK_SUBPASS_EXTERNAL)
// - store object in _renderpass
void GraphicsPipeline::createRenderPass(VkFormat colorAttachmentFormat, VkFormat depthAttachmentFormat)
{
    VkAttachmentReference inputAttachmentColor

    VkSubpassDescription subpassDescription {
        .flags = 0,
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .inputAttachmentCount = 2,
        .pInputAttachments = &inputAttachments,
        .
    };
}

// create a descriptor set layout object
// - binding 0: uniform buffer for the vertex shader
// - binding 1: image sampler for the fragment shader
// - store object in _descriptorSetLayout
void GraphicsPipeline::createDescriptorSetLayout()
{

}

// create a pipeline layout object
// - contains descriptor set layout from the previous function
// - store object in _pipeline layout
void GraphicsPipeline::createPipelineLayout()
{

}

// create a graphics pipeline object
// - create vertex shader module from file shaders/testapp.vert.spv
// - create fragment shader module from file shaders/testapp.frag.spv
// - create corresponding shader stage create info structures
// - create vertex input state create info structure
//   - binding is 0
//   - see locations in the vertex shader
//   - use sizeof and offsetof with Vertex structure
// - create input assemply state create info structure
//   - vertex data consists of a triangle list
// - create viewport state create info structure
//   - viewport and scissor will be dynamic state
// - create rasterization state create info structure
//   - set polygon mode to fill
// - create multisample state create info structure
//   - disable multisampling
// - create depth-stencil state create info structure
//   - enable depth test
//   - disable stencil test
// - create color blend state create info structure
//   - disable color blending
// - create dynamic state create info
//   - viewport and scissor are dynamic state
// - create graphics pipeline object
//   - use all previously created create infos
//   - use _pipelineLyout
//   - use _renderPass
// - store object in _graphicsPipeline
// - destroy the shader modules
void GraphicsPipeline::createPipeline()
{

}

// destroy the render pass object
void GraphicsPipeline::cleanupRenderPass()
{

}

// destroy the descriptor set layout object
void GraphicsPipeline::cleanupDescriptorSetLayout()
{

}

// destroy the pipeline layout object
void GraphicsPipeline::cleanupPipelineLayout()
{

}

// destroy the pipeline object
void GraphicsPipeline::cleanupPipeline()
{

}