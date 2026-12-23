#include "GraphicPipeline.hpp"

#include "utils.hpp"
#include "vertexbuffer.hpp"

#include <array>
#include <stdexcept>
#include <vector>

void GraphicPipeline::init(LogicalDevice &logicalDevice, SwapChain &swapChain,
                           vk::DescriptorSetLayout descriptorSetLayout) {
  auto &device = logicalDevice.getdevice();
  const vk::Format colorFormat = swapChain.getSurfaceFormat().format;

  const std::vector<char> shaderCode = readFile(shaderPath("basic.spv"));
  vk::ShaderModuleCreateInfo moduleInfo{};
  moduleInfo.codeSize = shaderCode.size();
  moduleInfo.pCode = reinterpret_cast<const uint32_t *>(shaderCode.data());
  vk::raii::ShaderModule shaderModule(device, moduleInfo);

  vk::PipelineShaderStageCreateInfo vertexStage{};
  vertexStage.stage = vk::ShaderStageFlagBits::eVertex;
  vertexStage.module = shaderModule;
  vertexStage.pName = "vertMain";

  vk::PipelineShaderStageCreateInfo fragmentStage{};
  fragmentStage.stage = vk::ShaderStageFlagBits::eFragment;
  fragmentStage.module = shaderModule;
  fragmentStage.pName = "fragMain";

  const std::array<vk::PipelineShaderStageCreateInfo, 2> shaderStages = {
      vertexStage, fragmentStage};

  const auto bindingDescription = Vertex::getBindingDescription();
  const auto attributeDescriptions = Vertex::getAttributeDescriptions();

  vk::PipelineVertexInputStateCreateInfo vertexInputInfo{};
  vertexInputInfo.vertexBindingDescriptionCount = 1;
  vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
  vertexInputInfo.vertexAttributeDescriptionCount =
      static_cast<uint32_t>(attributeDescriptions.size());
  vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();

  vk::PipelineInputAssemblyStateCreateInfo inputAssembly{};
  inputAssembly.topology = vk::PrimitiveTopology::eTriangleList;

  vk::PipelineViewportStateCreateInfo viewportState{};
  viewportState.viewportCount = 1;
  viewportState.scissorCount = 1;

  vk::PipelineRasterizationStateCreateInfo rasterizer{};
  rasterizer.depthClampEnable = VK_FALSE;
  rasterizer.rasterizerDiscardEnable = VK_FALSE;
  rasterizer.polygonMode = vk::PolygonMode::eFill;
  rasterizer.cullMode = vk::CullModeFlagBits::eNone;
  rasterizer.frontFace = vk::FrontFace::eCounterClockwise;
  rasterizer.depthBiasEnable = VK_FALSE;
  rasterizer.lineWidth = 1.0f;

  vk::PipelineMultisampleStateCreateInfo multisampling{};
  multisampling.rasterizationSamples = vk::SampleCountFlagBits::e1;
  multisampling.sampleShadingEnable = VK_FALSE;

  vk::PipelineColorBlendAttachmentState colorBlendAttachment{};
  colorBlendAttachment.blendEnable = VK_FALSE;
  colorBlendAttachment.colorWriteMask =
      vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG |
      vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;

  vk::PipelineColorBlendStateCreateInfo colorBlending{};
  colorBlending.logicOpEnable = VK_FALSE;
  colorBlending.attachmentCount = 1;
  colorBlending.pAttachments = &colorBlendAttachment;

  const std::array<vk::DynamicState, 2> dynamicStates = {
      vk::DynamicState::eViewport, vk::DynamicState::eScissor};

  vk::PipelineDynamicStateCreateInfo dynamicState{};
  dynamicState.dynamicStateCount =
      static_cast<uint32_t>(dynamicStates.size());
  dynamicState.pDynamicStates = dynamicStates.data();

  vk::PipelineLayoutCreateInfo layoutInfo{};
  layoutInfo.setLayoutCount = 1;
  layoutInfo.pSetLayouts = &descriptorSetLayout;
  layoutInfo.pushConstantRangeCount = 0;

  pipelineLayout = vk::raii::PipelineLayout(device, layoutInfo);

  vk::PipelineRenderingCreateInfo renderingInfo{};
  renderingInfo.colorAttachmentCount = 1;
  renderingInfo.pColorAttachmentFormats = &colorFormat;

  vk::GraphicsPipelineCreateInfo pipelineInfo{};
  pipelineInfo.pNext = &renderingInfo;
  pipelineInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
  pipelineInfo.pStages = shaderStages.data();
  pipelineInfo.pVertexInputState = &vertexInputInfo;
  pipelineInfo.pInputAssemblyState = &inputAssembly;
  pipelineInfo.pViewportState = &viewportState;
  pipelineInfo.pRasterizationState = &rasterizer;
  pipelineInfo.pMultisampleState = &multisampling;
  pipelineInfo.pColorBlendState = &colorBlending;
  pipelineInfo.pDynamicState = &dynamicState;
  pipelineInfo.layout = pipelineLayout;
  pipelineInfo.renderPass = nullptr;

  graphicPipeline = vk::raii::Pipeline(device, nullptr, pipelineInfo);
}
