#ifndef __SHADER_H__
#define __SHADER_H__

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>

#include <vulkan/vulkan.h>

class ShaderModule
{
public:
    ShaderModule() = default;

    VkShaderModule Handle();

    VkResult Create(VkDevice device, const char* filepath);
    VkResult Create(VkDevice device, const uint32_t* pCode, size_t codeSize);

    VkPipelineShaderStageCreateInfo StageCreateInfo(VkShaderStageFlagBits stage, const char* entry = "main");

private:
    VkShaderModule handle = VK_NULL_HANDLE;

    VkResult Create(VkDevice device, VkShaderModuleCreateInfo& createInfo);
};

#endif  /* __SHADER_H__ */