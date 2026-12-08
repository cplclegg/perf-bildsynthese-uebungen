//
// Created by tomnir on 04.12.26.
//
#include "GraphicsPipeline.hpp"
#include "VulkanUtils.hpp"
#include <vector>

// create a render pass object
// - with one color and one depth attachment
// - with one subpass
// - subpass depends on external subpass (srcSubpass = VK_SUBPASS_EXTERNAL)
// - store object in _renderpass
void GraphicsPipeline::createRenderPass(VkFormat colorAttachmentFormat, VkFormat depthAttachmentFormat)
{

    std::vector<VkAttachmentReference> attachmentReferences {};

    VkAttachmentReference colorAttachmentReference {
        .attachment = 0,
        .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
    };
    attachmentReferences.push_back(colorAttachmentReference);

    VkAttachmentReference depthAttachmentReference {
        .attachment = 1,
        .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
    };
    attachmentReferences.push_back(depthAttachmentReference);

    VkSubpassDescription subpassDescription {
        .flags = 0,
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .inputAttachmentCount {},
        .pInputAttachments = nullptr,
        .colorAttachmentCount = 1,
        .pColorAttachments = &colorAttachmentReference,
        .pResolveAttachments = nullptr,
        .pDepthStencilAttachment = &depthAttachmentReference,
        .preserveAttachmentCount {},
        .pPreserveAttachments = nullptr
    };

    std::vector<VkAttachmentDescription> attachmentDescriptions {};

    VkAttachmentDescription colorAttachmentDescription {
        .flags = 0,
        .format = colorAttachmentFormat,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
    };
    attachmentDescriptions.push_back(colorAttachmentDescription);

    VkAttachmentDescription depthAttachmentDescription {
        .flags = 0,
        .format = depthAttachmentFormat,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
        .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
        .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
    };
    attachmentDescriptions.push_back(depthAttachmentDescription);

    VkSubpassDependency subpassDependency {
        .srcSubpass = VK_SUBPASS_EXTERNAL,
        .dstSubpass = 0,
        .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .srcAccessMask = 0,
        .dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
        .dependencyFlags {}
    };

    VkRenderPassCreateInfo renderPassCI {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .attachmentCount = static_cast<uint32_t>(attachmentReferences.size()),
        .pAttachments = attachmentDescriptions.data(),
        .subpassCount = 1,
        .pSubpasses = &subpassDescription,
        .dependencyCount = 1,
        .pDependencies = &subpassDependency
    };
    if (vkCreateRenderPass(_device, &renderPassCI, nullptr, &_renderPass) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating render pass");
    }
}

// create a descriptor set layout object
// - binding 0: uniform buffer for the vertex shader
// - binding 1: image sampler for the fragment shader
// - store object in _descriptorSetLayout
void GraphicsPipeline::createDescriptorSetLayout()
{

    std::vector<VkDescriptorSetLayoutBinding> layoutBindings {};

    VkDescriptorSetLayoutBinding uniformBuffer {
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT,
        .pImmutableSamplers = nullptr};
    layoutBindings.push_back(uniformBuffer);

    VkDescriptorSetLayoutBinding imageSampler {
        .binding = 1,
        .descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT,
        .pImmutableSamplers = nullptr};
    layoutBindings.push_back(imageSampler);

    VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .bindingCount = static_cast<uint32_t>(layoutBindings.size()),
        .pBindings = layoutBindings.data()
    };

    if (vkCreateDescriptorSetLayout(_device, &descriptorSetLayoutCreateInfo, nullptr, &_descriptorSetLayout) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating descriptor set layout for graphics pipeline");
    }
}

// create a pipeline layout object
// - contains descriptor set layout from the previous function
// - store object in _pipeline layout
void GraphicsPipeline::createPipelineLayout()
{
    VkPipelineLayoutCreateInfo pipelineLayoutCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .setLayoutCount = 1,
        .pSetLayouts = &_descriptorSetLayout,
        .pushConstantRangeCount = 0,
        .pPushConstantRanges = nullptr
    };

    if (vkCreatePipelineLayout(_device, &pipelineLayoutCI, nullptr, &_pipelineLayout) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating graphics pipeline layout");
    }
}


void GraphicsPipeline::createPipeline()
{
    // create a graphics pipeline object

    // - create vertex shader module from file builddir/testapp.vert.spv
    // - create fragment shader module from file builddir/testapp.frag.spv
    auto vertexShaderCode = VulkanUtils::readFile("builddir/testapp.vert.spv");
    auto fragmentShaderCode = VulkanUtils::readFile("builddir/testapp.frag.spv");

    VkShaderModuleCreateInfo vertexModuleCI {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .codeSize = static_cast<uint32_t>(vertexShaderCode.size()),
        .pCode = reinterpret_cast<const uint32_t *>(vertexShaderCode.data())
    };
    VkShaderModuleCreateInfo fragmentModuleCI {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .codeSize = static_cast<uint32_t>(fragmentShaderCode.size()),
        .pCode = reinterpret_cast<const uint32_t *>(fragmentShaderCode.data())
    };

    VkShaderModule vertexShader {};
    VkShaderModule fragmentShader {};

    if (vkCreateShaderModule(_device, &vertexModuleCI, nullptr, &vertexShader) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating vertex shader module");
    }
    if (vkCreateShaderModule(_device, &fragmentModuleCI, nullptr, &fragmentShader) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating fragment shader module");
    }

    // - create corresponding shader stage create info structures
    VkPipelineShaderStageCreateInfo vertexShaderStageCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .stage = VK_SHADER_STAGE_VERTEX_BIT,
        .module = vertexShader,
        .pName = "main",
        .pSpecializationInfo = nullptr
    };
    VkPipelineShaderStageCreateInfo fragmentShaderStageCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
        .module = fragmentShader,
        .pName = "main",
        .pSpecializationInfo = nullptr
    };

    std::vector shaderStages {vertexShaderStageCI, fragmentShaderStageCI};

    // - create vertex input state create info structure
    //   - binding is 0
    //   - see locations in the vertex shader
    //   - use sizeof and offsetof with Vertex structure
    VkVertexInputBindingDescription vertexInputBindingDescription {
        .binding = 0,
        .stride = sizeof(Vertex),
        .inputRate = VK_VERTEX_INPUT_RATE_VERTEX
    };

    std::vector<VkVertexInputAttributeDescription> attribDescriptions {};
    VkVertexInputAttributeDescription vertexInputAttribDescriptionPosition {
        .location = 0,
        .binding = 0,
        .format = VK_FORMAT_R32G32B32_SFLOAT,
        .offset = offsetof(Vertex, pos)
    };
    attribDescriptions.push_back(vertexInputAttribDescriptionPosition);

    VkVertexInputAttributeDescription vertexInputAttribDescriptionTexCoord {
        .location = 1,
        .binding = 0,
        .format = VK_FORMAT_R32G32B32_SFLOAT,
        .offset = offsetof(Vertex, tex)
    };
    attribDescriptions.push_back(vertexInputAttribDescriptionTexCoord);

    VkPipelineVertexInputStateCreateInfo vertexInputStateCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .vertexBindingDescriptionCount = 1,
        .pVertexBindingDescriptions = &vertexInputBindingDescription,
        .vertexAttributeDescriptionCount = static_cast<uint32_t>(attribDescriptions.size()),
        .pVertexAttributeDescriptions = attribDescriptions.data()
    };

    // - create input assemply state create info structure
    //   - vertex data consists of a triangle list

    VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST,
        .primitiveRestartEnable = VK_FALSE
    };

    // - create viewport state create info structure
    //   - viewport and scissor will be dynamic state

    VkPipelineViewportStateCreateInfo viewportStateCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .viewportCount = 1,
        .pViewports = nullptr,
        .scissorCount = 1,
        .pScissors = nullptr
    };

    // - create rasterization state create info structure
    //   - set polygon mode to fill

    VkPipelineRasterizationStateCreateInfo rasterStateCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .depthClampEnable = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_NONE,
        .frontFace = VK_FRONT_FACE_CLOCKWISE,
        .depthBiasEnable = VK_FALSE,
        .depthBiasConstantFactor {},
        .depthBiasClamp {},
        .depthBiasSlopeFactor {},
        .lineWidth {}
    };

    // - create multisample state create info structure
    //   - disable multisampling

    VkPipelineMultisampleStateCreateInfo multisampleStateCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable = VK_FALSE,
        .minSampleShading {},
        .pSampleMask = nullptr,
        .alphaToCoverageEnable = VK_FALSE,
        .alphaToOneEnable = VK_FALSE
    };

    // - create depth-stencil state create info structure
    //   - enable depth test
    //   - disable stencil test

    VkPipelineDepthStencilStateCreateInfo depthStencilStateCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .depthTestEnable = VK_TRUE,
        .depthWriteEnable = VK_TRUE,
        .depthCompareOp = VK_COMPARE_OP_LESS,
        .depthBoundsTestEnable = VK_FALSE,
        .stencilTestEnable = VK_FALSE,
        .front {},
        .back {},
        .minDepthBounds = 0.0f,
        .maxDepthBounds = 1.0f
    };

    // - create color blend state create info structure
    //   - disable color blending

    VkPipelineColorBlendAttachmentState colorBlendAttachmentState {
        .blendEnable = VK_FALSE,
        .srcColorBlendFactor {},
        .dstColorBlendFactor {},
        .colorBlendOp {},
        .srcAlphaBlendFactor {},
        .dstAlphaBlendFactor {},
        .alphaBlendOp {},
        .colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT
    };

    VkPipelineColorBlendStateCreateInfo colorBlendStateCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .logicOpEnable = VK_FALSE,
        .logicOp = VK_LOGIC_OP_COPY,
        .attachmentCount = 1,
        .pAttachments = &colorBlendAttachmentState,
        .blendConstants {0.0f, 0.0f, 0.0f, 0.0f}
    };

    // - create dynamic state create info
    //   - viewport and scissor are dynamic state

    std::vector dynamicStates {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};

    VkPipelineDynamicStateCreateInfo dynamicStateCI {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
        .pDynamicStates = dynamicStates.data()
    };

    // - create graphics pipeline object
    //   - use all previously created create infos
    //   - use _pipelineLyout
    //   - use _renderPass

    VkGraphicsPipelineCreateInfo graphicsPipelineCI {
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = nullptr,
        .flags {},
        .stageCount = static_cast<uint32_t>(shaderStages.size()),
        .pStages = shaderStages.data(),
        .pVertexInputState = &vertexInputStateCI,
        .pInputAssemblyState = &inputAssemblyStateCI,
        .pTessellationState = nullptr,
        .pViewportState = &viewportStateCI,
        .pRasterizationState = &rasterStateCI,
        .pMultisampleState = &multisampleStateCI,
        .pDepthStencilState = &depthStencilStateCI,
        .pColorBlendState = &colorBlendStateCI,
        .pDynamicState = &dynamicStateCI,
        .layout = _pipelineLayout,
        .renderPass = _renderPass,
        .subpass {},
        .basePipelineHandle {},
        .basePipelineIndex {}
    };
    // - store object in _graphicsPipeline
    if (vkCreateGraphicsPipelines(_device, VK_NULL_HANDLE, 1, &graphicsPipelineCI, nullptr, &_graphicsPipeline) != VK_SUCCESS)
    {
        throw std::runtime_error("Error creating graphics pipeline");
    }

    // - destroy the shader modules
    vkDestroyShaderModule(_device, vertexShader, nullptr);
    vkDestroyShaderModule(_device, fragmentShader, nullptr);
}

// destroy the render pass object
void GraphicsPipeline::cleanupRenderPass()
{
    vkDestroyRenderPass(_device, _renderPass, nullptr);
}

// destroy the descriptor set layout object
void GraphicsPipeline::cleanupDescriptorSetLayout()
{
    vkDestroyDescriptorSetLayout(_device, _descriptorSetLayout, nullptr);
}

// destroy the pipeline layout object
void GraphicsPipeline::cleanupPipelineLayout()
{
    vkDestroyPipelineLayout(_device, _pipelineLayout, nullptr);
}

// destroy the pipeline object
void GraphicsPipeline::cleanupPipeline()
{
    vkDestroyPipeline(_device, _graphicsPipeline, nullptr);
}