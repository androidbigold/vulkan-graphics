#include "shader.h"

VkShaderModule ShaderModule::Handle()
{
    return handle;
}

VkPipelineShaderStageCreateInfo ShaderModule::StageCreateInfo(VkShaderStageFlagBits stage, const char* entry)
{
    VkPipelineShaderStageCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .pNext = nullptr,
        .flags = 0,
        .stage = stage,
        .module = Handle(),
        .pName = entry,
        .pSpecializationInfo = nullptr
    };

    return createInfo;
}

VkResult ShaderModule::Create(VkDevice device, const char* filepath)
{
    std::ifstream file(filepath, std::ios::ate | std::ios::binary);
    if (!file) {
        std::cerr << "[ shader ] ERROR: Failed to open the file: " << filepath << std::endl;
        return VK_RESULT_MAX_ENUM;
    }

    size_t fileSize = static_cast<size_t>(file.tellg());
    std::vector<uint32_t> binaries(fileSize / 4);
    file.seekg(0);
    file.read(reinterpret_cast<char*>(binaries.data()), fileSize);
    file.close();

    return Create(device, binaries.data(), fileSize);
}

VkResult ShaderModule::Create(VkDevice device, const uint32_t* pCode, size_t codeSize)
{
    VkShaderModuleCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO,
        .codeSize = codeSize,
        .pCode = pCode
    };

    return Create(device, createInfo);
}

VkResult ShaderModule::Create(VkDevice device, VkShaderModuleCreateInfo& createInfo)
{
    VkResult result = vkCreateShaderModule(device, &createInfo, nullptr, &handle);
    if (result != VK_SUCCESS)
        std::cerr << "[ shader ] ERROR: Failed to create a shader module! Error code: " << static_cast<int32_t>(result) << std::endl;
    return result;
}
