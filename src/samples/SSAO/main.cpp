#include "utils.h"
#include "camera.h"
#include "shader.h"

#define SCREEN_SPACE_WIDTH 1280
#define SCREEN_SPACE_HEIGHT 720

GLFWwindow* pWindow;
VkExtent2D windowSize = { SCREEN_SPACE_WIDTH, SCREEN_SPACE_HEIGHT };
const char* windowTitle = "SSAO";

// keyboard
static bool keys[1024] = { false };
static GLfloat deltaTime = 0.0f;
static GLfloat lastTime = 0.0f;

// mouse
static bool firstMouse = true;
static GLfloat lastX = SCREEN_SPACE_WIDTH / 2.0f;
static GLfloat lastY = SCREEN_SPACE_HEIGHT / 2.0f;

// camera
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
static GLfloat fov = 50.0f;

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(yoffset);
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    GLfloat xoffset = xpos - lastX;
    GLfloat yoffset = ypos - lastY;

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

void do_movement()
{
    if (keys[GLFW_KEY_W])
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (keys[GLFW_KEY_S])
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (keys[GLFW_KEY_A])
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (keys[GLFW_KEY_D])
        camera.ProcessKeyboard(RIGHT, deltaTime);
}

void keyboard_callback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, GL_TRUE);

    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS)
            keys[key] = true;
        else if (action == GLFW_RELEASE)
            keys[key] = false;
    }
}

#ifndef NDEBUG
static VKAPI_ATTR VkBool32 VKAPI_CALL debug_utils_messenger_callback(VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity, VkDebugUtilsMessageTypeFlagsEXT messageType, const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData, void* pUserData) {
    std::cerr << pCallbackData->pMessage << std::endl << std::endl;
    return VK_FALSE;
}
#endif

int main()
{
    VkResult result;
    int viewWidth;
    int viewHeight;

    // create glfw window
    if (!glfwInit()) {
        std::cerr << "[ GLFW ] ERROR: Failed to initialize GLFW!" << std::endl;
        return -1;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);  // no need to create OpenGL context
    glfwWindowHint(GLFW_RESIZABLE, false);

    pWindow = glfwCreateWindow(windowSize.width, windowSize.height, windowTitle, nullptr, nullptr);
    if (!pWindow) {
        std::cerr << "[ GLFW ] ERROR: Failed to create a glfw window!" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(pWindow);
    glfwSetInputMode(pWindow, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);  // hide mouse pointer and keep in the window

    // set controller callbacks
    glfwSetScrollCallback(pWindow, scroll_callback);
    glfwSetCursorPosCallback(pWindow, mouse_callback);
    glfwSetKeyCallback(pWindow, keyboard_callback);

    // adapt to high DPI screen
    glfwGetFramebufferSize(pWindow, &viewWidth, &viewHeight);

    // check vulkan extensions
    uint32_t extensionCount = 0;
    const char** extensionNames;
    extensionNames = glfwGetRequiredInstanceExtensions(&extensionCount);
    if (!extensionNames) {
        std::cerr << "[ GLFW ] ERROR: Vulkan is not available on this machine!" << std::endl;
        glfwTerminate();
        return -1;
    }

    std::vector<const char*> instanceLayers;
    std::vector<const char*> instanceExtensions;
    std::vector<const char*> deviceExtensions;

    std::cout << "Required instance extenions:" << std::endl;
    for (uint32_t i = 0; i < extensionCount; i++) {
        std::cout << "\t" << extensionNames[i] << std::endl;
        instanceExtensions.push_back(extensionNames[i]);
    }
    // std::set<const char*> insSet(instanceExtensions.begin(), instanceExtensions.end());
    // instanceExtensions.assign(insSet.begin(), insSet.end());

    deviceExtensions.push_back(VK_KHR_SWAPCHAIN_EXTENSION_NAME);

#ifndef NDEBUG
    instanceLayers.push_back("VK_LAYER_KHRONOS_validation");
    instanceExtensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);

    VkDebugUtilsMessengerCreateInfoEXT debugUtilsMessengerCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
        .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
        .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT | VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
        .pfnUserCallback = debug_utils_messenger_callback
    };
#endif

    // create vulkan instance
    VkInstance instance;
    VkApplicationInfo applicationInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .apiVersion = VK_API_VERSION_1_3,
    };

    VkInstanceCreateInfo instanceCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
    #ifndef NDEBUG
        .pNext = &debugUtilsMessengerCreateInfo,
    #endif
        .pApplicationInfo = &applicationInfo,
        .enabledLayerCount = static_cast<uint32_t>(instanceLayers.size()),
        .ppEnabledLayerNames = instanceLayers.data(),
        .enabledExtensionCount = static_cast<uint32_t>(instanceExtensions.size()),
        .ppEnabledExtensionNames = instanceExtensions.data()
    };

    std::cout << "Enabled instance layers:" << std::endl;
    for (uint32_t i = 0; i < instanceLayers.size(); i++) {
        std::cout << "\t" << instanceLayers[i] << std::endl;
    }

    std::cout << "Enabled instance extensions:" << std::endl;
    for (uint32_t i = 0; i < instanceExtensions.size(); i++) {
        std::cout << "\t" << instanceExtensions[i] << std::endl;
    }

    result = vkCreateInstance(&instanceCreateInfo, nullptr, &instance);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a vulkan instance! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // create surface for glfw window
    VkSurfaceKHR surface;
    result = glfwCreateWindowSurface(instance, pWindow, nullptr, &surface);
    if (result != VK_SUCCESS) {
        std::cerr << "[ GLFW ] ERROR: Failed to create a window surface! Error code: " << static_cast<int32_t>(result) << std::endl;
        glfwTerminate();
        return result;
    }

    // find available physical device
    uint32_t deviceCount;
    std::vector<VkPhysicalDevice> availablePhysicalDevices;

    result = vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to get the count of physical devices! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    if (deviceCount == 0) {
        std::cerr << "[ VULKAN ] ERROR: Failed to find any physical device supports vulkan!" << std::endl;
        return result;
    }

    availablePhysicalDevices.resize(deviceCount);
    result = vkEnumeratePhysicalDevices(instance, &deviceCount, availablePhysicalDevices.data());
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to enumerate physical devices! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // default to choose device 0, check queue family
    uint32_t deviceIndex = 0;
    VkPhysicalDevice physicalDevice = availablePhysicalDevices[deviceIndex];
    uint32_t presentationQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    uint32_t graphicsQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    uint32_t queueFamilyCount = 0;
    std::vector<VkQueueFamilyProperties> queueFamilyProperties;

    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, nullptr);
    if (queueFamilyCount == 0) {
        std::cerr << "[ VULKAN ] ERROR: no queue family found on device " << deviceIndex << std::endl;
        return -1;
    }

    queueFamilyProperties.resize(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &queueFamilyCount, queueFamilyProperties.data());

    for (uint32_t i = 0; i < queueFamilyCount; i++) {
        VkBool32 supportPresentation = false;
        VkBool32 supportGraphics = queueFamilyProperties[i].queueFlags & VK_QUEUE_GRAPHICS_BIT;

        if (surface)
            vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, i, surface, &supportPresentation);
        
        if (supportPresentation && supportGraphics) {
            presentationQueueFamilyIndex = i;
            graphicsQueueFamilyIndex = i;
            break;
        }

        if (supportPresentation && presentationQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED)
            presentationQueueFamilyIndex = i;
        
        if (supportGraphics && graphicsQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED)
            graphicsQueueFamilyIndex = i;
    }

    if (presentationQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED || graphicsQueueFamilyIndex == VK_QUEUE_FAMILY_IGNORED) {
        std::cerr << "[ VULKAN ] ERROR: Failed to find queue family supports presentation and graphics on device " << deviceIndex << std::endl;
        return -1;
    }

    // create a logical device
    float queuePriority = 1.0f;
    VkDeviceQueueCreateInfo queueCreateInfos[2] = {
        {
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = presentationQueueFamilyIndex,
            .queueCount = 1,
            .pQueuePriorities = &queuePriority
        },  // create a presentation queue to display
        {
            .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
            .queueFamilyIndex = graphicsQueueFamilyIndex,
            .queueCount = 1,
            .pQueuePriorities = &queuePriority
        }  // create a graphics queue to rendering
    };

    VkPhysicalDeviceFeatures physicalDeviceFeatures;
    vkGetPhysicalDeviceFeatures(physicalDevice, &physicalDeviceFeatures);

    VkDeviceCreateInfo deviceCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = queueFamilyCount,
        .pQueueCreateInfos = queueCreateInfos,
        .enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size()),
        .ppEnabledExtensionNames = deviceExtensions.data(),
        .pEnabledFeatures = &physicalDeviceFeatures
    };

    VkDevice device;
    result = vkCreateDevice(physicalDevice, &deviceCreateInfo, nullptr, &device);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a vulkan logical device! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // fetch queues and properties
    VkQueue presentationQueue;
    VkQueue graphicsQueue;
    VkPhysicalDeviceProperties physicalDeviceProperties;
    VkPhysicalDeviceMemoryProperties physicalDeviceMemoryProperties;

    vkGetDeviceQueue(device, presentationQueueFamilyIndex, 0, &presentationQueue);
    vkGetDeviceQueue(device, graphicsQueueFamilyIndex, 0, &graphicsQueue);
    vkGetPhysicalDeviceProperties(physicalDevice, &physicalDeviceProperties);
    vkGetPhysicalDeviceMemoryProperties(physicalDevice, &physicalDeviceMemoryProperties);

    std::cout << "Renderer: " << physicalDeviceProperties.deviceName << std::endl;

    // create swapchain
    VkSwapchainKHR swapchain;
    VkSwapchainCreateInfoKHR swapchainCreateInfo = {};

    swapchainCreateInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    swapchainCreateInfo.surface = surface;
    swapchainCreateInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;  // image in swapchain is exclusive by one queue family for best performence
    swapchainCreateInfo.clipped = VK_TRUE;  // drop the pixels won't be displayed in the window

    VkSurfaceCapabilitiesKHR surfaceCapabilities;
    result = vkGetPhysicalDeviceSurfaceCapabilitiesKHR(physicalDevice, surface, &surfaceCapabilities);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to get physical device surface capabilities! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    if (surfaceCapabilities.maxImageCount > surfaceCapabilities.minImageCount)
        swapchainCreateInfo.minImageCount = surfaceCapabilities.minImageCount + 1;
    else
        swapchainCreateInfo.minImageCount = surfaceCapabilities.minImageCount;
    
    if (surfaceCapabilities.currentExtent.width != -1)
        swapchainCreateInfo.imageExtent = surfaceCapabilities.currentExtent;
    else {
        uint32_t width = SCREEN_SPACE_WIDTH;
        uint32_t height = SCREEN_SPACE_HEIGHT;
        
        if (width < surfaceCapabilities.minImageExtent.width)
            width = surfaceCapabilities.minImageExtent.width;
        if (width > surfaceCapabilities.maxImageExtent.width)
            width = surfaceCapabilities.maxImageExtent.width;
        
        if (height < surfaceCapabilities.minImageExtent.height)
            height = surfaceCapabilities.minImageExtent.height;
        if (height > surfaceCapabilities.maxImageExtent.height)
            height = surfaceCapabilities.maxImageExtent.height;

        swapchainCreateInfo.imageExtent = VkExtent2D{ width, height };
    }
    
    swapchainCreateInfo.imageArrayLayers = 1;
    swapchainCreateInfo.preTransform = surfaceCapabilities.currentTransform;

    if (surfaceCapabilities.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR) {
        swapchainCreateInfo.compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
    } else {
        for (size_t i = 0; i < 4; i++) {
            // find the first non-zero bit
            if (surfaceCapabilities.supportedCompositeAlpha & (1 << i)) {
                swapchainCreateInfo.compositeAlpha = VkCompositeAlphaFlagBitsKHR(surfaceCapabilities.supportedCompositeAlpha & (1 << i));
                break;
            }
        }
    }

    swapchainCreateInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;  // swapchain image must be a color attachment
    if (surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_SRC_BIT)
        swapchainCreateInfo.imageUsage |= VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    if (surfaceCapabilities.supportedUsageFlags & VK_IMAGE_USAGE_TRANSFER_DST_BIT)
        swapchainCreateInfo.imageUsage |= VK_IMAGE_USAGE_TRANSFER_DST_BIT;
    
    uint32_t surfaceFormatCount;
    std::vector<VkSurfaceFormatKHR> availableSurfaceFormats;

    result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, nullptr);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to get the count of surface formats! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    if (surfaceFormatCount == 0) {
        std::cerr << "[ VULKAN ] ERROR: Failed to found any supported surface format!" << std::endl;
        return -1;
    }

    availableSurfaceFormats.resize(surfaceFormatCount);
    result = vkGetPhysicalDeviceSurfaceFormatsKHR(physicalDevice, surface, &surfaceFormatCount, availableSurfaceFormats.data());
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to get available surface formats! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    std::cout << "available surface format:" << std::endl;
    for (size_t i = 0; i < surfaceFormatCount; i++) {
        std::cout << "\tformat: " << availableSurfaceFormats[i].format << ", colorSpace: " << availableSurfaceFormats[i].colorSpace << std::endl;
    }

    swapchainCreateInfo.imageFormat = availableSurfaceFormats[0].format;
    swapchainCreateInfo.imageColorSpace = availableSurfaceFormats[0].colorSpace;

    // uint32_t surfacePresentModeCount;
    // std::vector<VkPresentModeKHR> surfacePresentModes;

    // result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &surfacePresentModeCount, nullptr);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to get the count of surface present modes! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // if (surfacePresentModeCount == 0) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to find any surface present mode!" << std::endl;
    //     return -1;
    // }

    // surfacePresentModes.resize(surfacePresentModeCount);
    // result = vkGetPhysicalDeviceSurfacePresentModesKHR(physicalDevice, surface, &surfacePresentModeCount, surfacePresentModes.data());
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to get surface present modes! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    swapchainCreateInfo.presentMode = VK_PRESENT_MODE_MAILBOX_KHR;
    result = vkCreateSwapchainKHR(device, &swapchainCreateInfo, nullptr, &swapchain);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a swapchain! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // get swapchain images and create image views
    uint32_t swapchainImageCount;
    std::vector<VkImage> swapchainImages;
    std::vector<VkImageView> swapchainImageViews;

    result = vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, nullptr);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to get the count of swapchain images! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    swapchainImages.resize(swapchainImageCount);
    result = vkGetSwapchainImagesKHR(device, swapchain, &swapchainImageCount, swapchainImages.data());
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to get swapchain images! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    swapchainImageViews.resize(swapchainImageCount);
    VkImageViewCreateInfo imageViewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = swapchainCreateInfo.imageFormat,
        .subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 }
    };
    for (size_t i = 0; i < swapchainImageCount; i++) {
        imageViewCreateInfo.image = swapchainImages[i];
        result = vkCreateImageView(device, &imageViewCreateInfo, nullptr, &swapchainImageViews[i]);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to create a swapchain image view! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }
    }

    // create renderPass and framebuffers
    VkRenderPass renderPass;

    VkAttachmentDescription attachmentDescriptions[2] = {
        {
            .format = swapchainCreateInfo.imageFormat,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
        },  // color attachment
        {
            .format = VK_FORMAT_D24_UNORM_S8_UINT,
            .samples = VK_SAMPLE_COUNT_1_BIT,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .stencilLoadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE,
            .initialLayout = VK_IMAGE_LAYOUT_UNDEFINED,
            .finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
        }  // depth stencil attachment
    };
    VkAttachmentReference attachmentReferences[2] = {
        { 0, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL },
        { 1, VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL }
    };
    VkSubpassDescription subpassDescription = {
        .pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS,
        .colorAttachmentCount = 1,
        .pColorAttachments = &attachmentReferences[0],
        .pDepthStencilAttachment = &attachmentReferences[1]
    };
    VkSubpassDependency subpassDependency = {
        .srcSubpass = VK_SUBPASS_EXTERNAL,
        .dstSubpass = 0,
        .srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
        .dstStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT,
        .srcAccessMask = 0,
        .dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
        .dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT
    };
    VkRenderPassCreateInfo renderPassCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO,
        .attachmentCount = 2,
        .pAttachments = attachmentDescriptions,
        .subpassCount = 1,
        .pSubpasses = &subpassDescription,
        .dependencyCount = 1,
        .pDependencies = &subpassDependency
    };
    result = vkCreateRenderPass(device, &renderPassCreateInfo, nullptr, &renderPass);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a render pass! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkBufferCreateInfo bufferCreateInfo = { .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO };
    VkMemoryRequirements memoryRequirements;
    VkMemoryAllocateInfo memoryAllocateInfo = { .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO };
    VkMemoryPropertyFlags desiredMemoryProperties;

    // create depth stencil attachments
    std::vector<VkImage> depthStencilImages;
    std::vector<VkImageView> depthStencilImageViews;
    std::vector<VkDeviceMemory> depthStencilDeviceMemories;

    depthStencilImages.resize(swapchainImageCount);
    depthStencilImageViews.resize(swapchainImageCount);
    depthStencilDeviceMemories.resize(swapchainImageCount);

    VkImageCreateInfo depthStencilImageCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
        .imageType = VK_IMAGE_TYPE_2D,
        .format = VK_FORMAT_D24_UNORM_S8_UINT,
        .extent = { windowSize.width, windowSize.height, 1 },
        .mipLevels = 1,
        .arrayLayers = 1,
        .samples = VK_SAMPLE_COUNT_1_BIT,
        .usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT
    };

    VkImageAspectFlags aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT | VK_IMAGE_ASPECT_STENCIL_BIT;

    VkImageViewCreateInfo depthStencilImageViewCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
        .viewType = VK_IMAGE_VIEW_TYPE_2D,
        .format = depthStencilImageCreateInfo.format,
        .subresourceRange = { aspectMask, 0, 1, 0, 1 }
    };

    std::vector<VkFramebuffer> framebuffers;
    framebuffers.resize(swapchainImageCount);

    VkFramebufferCreateInfo framebufferCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
        .renderPass = renderPass,
        .attachmentCount = 2,
        .width = windowSize.width,  // swapchainCreateInfo.imageExtent.width
        .height = windowSize.height,  // swapchainCreateInfo.imageExtent.height
        .layers = 1
    };

    for (size_t i = 0; i < swapchainImageCount; i++) {
        result = vkCreateImage(device, &depthStencilImageCreateInfo, nullptr, &depthStencilImages[i]);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to create a depth stencil image! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }

        vkGetImageMemoryRequirements(device, depthStencilImages[i], &memoryRequirements);
        memoryAllocateInfo.allocationSize = memoryRequirements.size;
        memoryAllocateInfo.memoryTypeIndex = UINT32_MAX;
        desiredMemoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
        for (size_t i = 0; i < physicalDeviceMemoryProperties.memoryTypeCount; i++) {
            if ((memoryRequirements.memoryTypeBits & 1 << i) && ((physicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & desiredMemoryProperties) == desiredMemoryProperties)) {
                memoryAllocateInfo.memoryTypeIndex = i;
                break;
            }
        }
        if (memoryAllocateInfo.memoryTypeIndex >= physicalDeviceMemoryProperties.memoryTypeCount) {
            std::cerr << "[ VULKAN ] ERROR: Invalid memory type index!" << std::endl;
            return VK_RESULT_MAX_ENUM;
        }

        result = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, &depthStencilDeviceMemories[i]);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to allocate memory! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }

        result = vkBindImageMemory(device, depthStencilImages[i], depthStencilDeviceMemories[i], 0);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to attach the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }

        depthStencilImageViewCreateInfo.image = depthStencilImages[i];
        result = vkCreateImageView(device, &depthStencilImageViewCreateInfo, nullptr, &depthStencilImageViews[i]);

        VkImageView attachments[2] = { swapchainImageViews[i], depthStencilImageViews[i] };
        framebufferCreateInfo.pAttachments = attachments;

        result = vkCreateFramebuffer(device, &framebufferCreateInfo, nullptr, &framebuffers[i]);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to create framebuffers! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }
    }

    // create pipeline layout
    struct uniform {
        glm::mat4 proj;
        glm::mat4 view;
        glm::mat4 model;
    };

    VkDescriptorSetLayout descriptorSetLayout;
    VkPipelineLayout pipelineLayout;

    VkDescriptorSetLayoutBinding descriptorSetLayoutBinding = {
        .binding = 0,
        .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
        .descriptorCount = 1,
        .stageFlags = VK_SHADER_STAGE_VERTEX_BIT
    };
    VkDescriptorSetLayoutCreateInfo descriptorSetLayoutCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .bindingCount = 1,
        .pBindings = &descriptorSetLayoutBinding
    };
    result = vkCreateDescriptorSetLayout(device, &descriptorSetLayoutCreateInfo, nullptr, &descriptorSetLayout);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a descriptor set layout! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkPipelineLayoutCreateInfo pipelineLayoutCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1,
        .pSetLayouts = &descriptorSetLayout
    };
    result = vkCreatePipelineLayout(device, &pipelineLayoutCreateInfo, nullptr, &pipelineLayout);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a pipeline layout! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // create pipeline
    VkPipeline pipeline;
    ShaderModule vertexShader;
    ShaderModule fragmentShader;

    vertexShader.Create(device, "./shader/basic.vert.spv");
    fragmentShader.Create(device, "./shader/basic.frag.spv");

    VkPipelineShaderStageCreateInfo shaderStageCreateInfos[2] = {
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_VERTEX_BIT,
            .module = vertexShader.Handle(),
            .pName = "main"
        },
        {
            .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
            .stage = VK_SHADER_STAGE_FRAGMENT_BIT,
            .module = fragmentShader.Handle(),
            .pName = "main"
        }
    };

    struct vertex {
        glm::vec3 position;
        glm::vec3 normal;
    };

    // Input Assembly
    VkPipelineInputAssemblyStateCreateInfo inputAssemblyStateCreateInfo = {};
    inputAssemblyStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    inputAssemblyStateCreateInfo.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    // Vertex Input
    VkVertexInputBindingDescription vertexInputBindings[] = {
        { 0, sizeof(vertex), VK_VERTEX_INPUT_RATE_VERTEX }
    };

    VkVertexInputAttributeDescription vertexInputAttributes[] = {
        { 0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(vertex, position) },
        { 1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(vertex, normal) }
    };

    VkPipelineVertexInputStateCreateInfo vertexInputStateCreateInfo = {};
    vertexInputStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vertexInputStateCreateInfo.vertexBindingDescriptionCount = 1;
    vertexInputStateCreateInfo.pVertexBindingDescriptions = vertexInputBindings;
    vertexInputStateCreateInfo.vertexAttributeDescriptionCount = 2;
    vertexInputStateCreateInfo.pVertexAttributeDescriptions = vertexInputAttributes;

    // Viewport
    VkViewport viewport = { 0.0f, 0.0f, float(windowSize.width), float(windowSize.height), 0.0f, 1.0f };
    VkRect2D scissor = { VkOffset2D{}, windowSize };

    VkPipelineViewportStateCreateInfo viewportStateCreateInfo = {};
    viewportStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    viewportStateCreateInfo.viewportCount = 1;
    viewportStateCreateInfo.pViewports = &viewport;
    viewportStateCreateInfo.scissorCount = 1;
    viewportStateCreateInfo.pScissors = &scissor;

    // Multisample
    VkPipelineMultisampleStateCreateInfo multisampleStateCreateInfo = {};
    multisampleStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    multisampleStateCreateInfo.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // Color Blend
    VkPipelineColorBlendAttachmentState colorBlendAttachmentState = {};
    colorBlendAttachmentState.colorWriteMask = 0b1111;
    VkPipelineColorBlendStateCreateInfo colorBlendStateCreateInfo = {};
    colorBlendStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    colorBlendStateCreateInfo.attachmentCount = 1;
    colorBlendStateCreateInfo.pAttachments = &colorBlendAttachmentState;

    // Tessellation
    VkPipelineTessellationStateCreateInfo tessellationStateCreateInfo = {};
    tessellationStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_TESSELLATION_STATE_CREATE_INFO;

    // Rasterization
    VkPipelineRasterizationStateCreateInfo rasterizationStateCreateInfo = {};
    rasterizationStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rasterizationStateCreateInfo.cullMode = VK_CULL_MODE_BACK_BIT;
    rasterizationStateCreateInfo.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

    // Depth & Stencil
    VkPipelineDepthStencilStateCreateInfo depthStencilStateCreateInfo = {};
    depthStencilStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    depthStencilStateCreateInfo.depthTestEnable = VK_TRUE;
    depthStencilStateCreateInfo.depthWriteEnable = VK_TRUE;
    depthStencilStateCreateInfo.depthCompareOp = VK_COMPARE_OP_LESS;

    // Dynamic
    VkPipelineDynamicStateCreateInfo dynamicStateCreateInfo = {};
    dynamicStateCreateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;

    VkGraphicsPipelineCreateInfo pipelineCreateInfo = {};
    pipelineCreateInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pipelineCreateInfo.layout = pipelineLayout;
    pipelineCreateInfo.renderPass = renderPass;
    pipelineCreateInfo.stageCount = 2;
    pipelineCreateInfo.pStages = shaderStageCreateInfos;
    pipelineCreateInfo.pVertexInputState = &vertexInputStateCreateInfo;
    pipelineCreateInfo.pInputAssemblyState = &inputAssemblyStateCreateInfo;
    pipelineCreateInfo.pTessellationState = &tessellationStateCreateInfo;
    pipelineCreateInfo.pViewportState = &viewportStateCreateInfo;
    pipelineCreateInfo.pRasterizationState = &rasterizationStateCreateInfo;
    pipelineCreateInfo.pMultisampleState = &multisampleStateCreateInfo;
    pipelineCreateInfo.pDepthStencilState = &depthStencilStateCreateInfo;
    pipelineCreateInfo.pColorBlendState = &colorBlendStateCreateInfo;
    pipelineCreateInfo.pDynamicState = &dynamicStateCreateInfo;

    result = vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipelineCreateInfo, nullptr, &pipeline);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a graphics pipeline! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // command
    VkCommandBuffer commandBuffer;
    VkCommandPool commandPool;

    VkCommandPoolCreateInfo commandPoolCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = graphicsQueueFamilyIndex
    };
    result = vkCreateCommandPool(device, &commandPoolCreateInfo, nullptr, &commandPool);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a command pool! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkCommandBufferAllocateInfo commandBufferAllocateInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = commandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };
    result = vkAllocateCommandBuffers(device, &commandBufferAllocateInfo, &commandBuffer);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to allocate command buffers! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // vertex data
    vertex vertices[] = {
        // right
        { {  1,  1, -1 }, {  1,  0,  0 } },
        { {  1, -1, -1 }, {  1,  0,  0 } },
        { {  1,  1,  1 }, {  1,  0,  0 } },
        { {  1,  1,  1 }, {  1,  0,  0 } },
        { {  1, -1, -1 }, {  1,  0,  0 } },
        { {  1, -1,  1 }, {  1,  0,  0 } },
        // left
        { { -1,  1,  1 }, { -1,  0,  0 } },
        { { -1, -1,  1 }, { -1,  0,  0 } },
        { { -1,  1, -1 }, { -1,  0,  0 } },
        { { -1,  1, -1 }, { -1,  0,  0 } },
        { { -1, -1,  1 }, { -1,  0,  0 } },
        { { -1, -1, -1 }, { -1,  0,  0 } },
        // top
        { {  1,  1, -1 }, {  0,  1,  0 } },
        { {  1,  1,  1 }, {  0,  1,  0 } },
        { { -1,  1, -1 }, {  0,  1,  0 } },
        { { -1,  1, -1 }, {  0,  1,  0 } },
        { {  1,  1,  1 }, {  0,  1,  0 } },
        { { -1,  1,  1 }, {  0,  1,  0 } },
        // bottom
        { {  1, -1, -1 }, {  0, -1,  0 } },
        { { -1, -1, -1 }, {  0, -1,  0 } },
        { {  1, -1,  1 }, {  0, -1,  0 } },
        { {  1, -1,  1 }, {  0, -1,  0 } },
        { { -1, -1, -1 }, {  0, -1,  0 } },
        { { -1, -1,  1 }, {  0, -1,  0 } },
        // far
        { {  1,  1,  1 }, {  0,  0,  1 } },
        { {  1, -1,  1 }, {  0,  0,  1 } },
        { { -1,  1,  1 }, {  0,  0,  1 } },
        { { -1,  1,  1 }, {  0,  0,  1 } },
        { {  1, -1,  1 }, {  0,  0,  1 } },
        { { -1, -1,  1 }, {  0,  0,  1 } },
        // near
        { { -1,  1, -1 }, {  0,  0, -1 } },
        { { -1, -1, -1 }, {  0,  0, -1 } },
        { {  1,  1, -1 }, {  0,  0, -1 } },
        { {  1,  1, -1 }, {  0,  0, -1 } },
        { { -1, -1, -1 }, {  0,  0, -1 } },
        { {  1, -1, -1 }, {  0,  0, -1 } }
    };

    // index data
    // uint16_t indices[36] = {
    //      0,  1,  2,  2,  1,  3,
    //      4,  5,  6,  6,  5,  7,
    //      8,  9, 10, 10,  9, 11,
    //     12, 13, 14, 14, 13, 15,
    //     16, 17, 18, 18, 17, 19,
    //     20, 21, 22, 22, 21, 23
    // };

    VkBuffer stagingBuffer = VK_NULL_HANDLE;
    VkDeviceMemory stagingDeviceMemory = VK_NULL_HANDLE;
    void* stagingData;
    VkCommandBuffer transferCommandBuffer;
    VkBufferCopy copyRegion;

    VkCommandBufferBeginInfo transferCommandBufferBeginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };

    // vertex buffer
    VkBuffer vertexBuffer;
    bufferCreateInfo.size = sizeof vertices;
    bufferCreateInfo.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    result = vkCreateBuffer(device, &bufferCreateInfo, nullptr, &vertexBuffer);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkDeviceMemory vertexDeviceMemory;
    vkGetBufferMemoryRequirements(device, vertexBuffer, &memoryRequirements);
    memoryAllocateInfo.allocationSize = memoryRequirements.size;
    memoryAllocateInfo.memoryTypeIndex = UINT32_MAX;
    desiredMemoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    for (size_t i = 0; i < physicalDeviceMemoryProperties.memoryTypeCount; i++) {
        if ((memoryRequirements.memoryTypeBits & 1 << i) && ((physicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & desiredMemoryProperties) == desiredMemoryProperties)) {
            memoryAllocateInfo.memoryTypeIndex = i;
            break;
        }
    }
    if (memoryAllocateInfo.memoryTypeIndex >= physicalDeviceMemoryProperties.memoryTypeCount) {
        std::cerr << "[ VULKAN ] ERROR: Invalid memory type index!" << std::endl;
        return VK_RESULT_MAX_ENUM;
    }

    result = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, &vertexDeviceMemory);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to allocate memory! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    result = vkBindBufferMemory(device, vertexBuffer, vertexDeviceMemory, 0);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to attach the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // vertex data copy from staging
    bufferCreateInfo.size = sizeof vertices;
    bufferCreateInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    result = vkCreateBuffer(device, &bufferCreateInfo, nullptr, &stagingBuffer);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    vkGetBufferMemoryRequirements(device, stagingBuffer, &memoryRequirements);
    memoryAllocateInfo.allocationSize = memoryRequirements.size;
    memoryAllocateInfo.memoryTypeIndex = UINT32_MAX;
    desiredMemoryProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    for (size_t i = 0; i < physicalDeviceMemoryProperties.memoryTypeCount; i++) {
        if ((memoryRequirements.memoryTypeBits & 1 << i) && ((physicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & desiredMemoryProperties) == desiredMemoryProperties)) {
            memoryAllocateInfo.memoryTypeIndex = i;
            break;
        }
    }
    if (memoryAllocateInfo.memoryTypeIndex >= physicalDeviceMemoryProperties.memoryTypeCount) {
        std::cerr << "[ VULKAN ] ERROR: Invalid memory type index!" << std::endl;
        return VK_RESULT_MAX_ENUM;
    }

    result = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, &stagingDeviceMemory);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to allocate memory! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    result = vkBindBufferMemory(device, stagingBuffer, stagingDeviceMemory, 0);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to attach the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    result = vkMapMemory(device, stagingDeviceMemory, 0, sizeof vertices, 0, &stagingData);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to map the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    memcpy(stagingData, &vertices, sizeof vertices);

    vkUnmapMemory(device, stagingDeviceMemory);

    result = vkAllocateCommandBuffers(device, &commandBufferAllocateInfo, &transferCommandBuffer);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to allocate command buffers! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    result = vkBeginCommandBuffer(transferCommandBuffer, &transferCommandBufferBeginInfo);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to begin a command buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    copyRegion = { 0, 0, sizeof vertices };
    vkCmdCopyBuffer(transferCommandBuffer, stagingBuffer, vertexBuffer, 1, &copyRegion);

    result = vkEndCommandBuffer(transferCommandBuffer);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to end a command buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // vkFreeMemory(device, stagingDeviceMemory, nullptr);
    // stagingDeviceMemory = VK_NULL_HANDLE;
    // vkDestroyBuffer(device, stagingBuffer, nullptr);
    // stagingBuffer = VK_NULL_HANDLE;

    // index buffer
    // VkBuffer indexBuffer;
    // bufferCreateInfo.size = sizeof indices;
    // bufferCreateInfo.usage = VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    // result = vkCreateBuffer(device, &bufferCreateInfo, nullptr, &indexBuffer);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to create a buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // VkDeviceMemory indexDeviceMemory;
    // vkGetBufferMemoryRequirements(device, indexBuffer, &memoryRequirements);
    // memoryAllocateInfo.allocationSize = memoryRequirements.size;
    // memoryAllocateInfo.memoryTypeIndex = UINT32_MAX;
    // desiredMemoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;
    // for (size_t i = 0; i < physicalDeviceMemoryProperties.memoryTypeCount; i++) {
    //     if ((memoryRequirements.memoryTypeBits & 1 << i) && ((physicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & desiredMemoryProperties) == desiredMemoryProperties)) {
    //         memoryAllocateInfo.memoryTypeIndex = i;
    //         break;
    //     }
    // }
    // if (memoryAllocateInfo.memoryTypeIndex >= physicalDeviceMemoryProperties.memoryTypeCount) {
    //     std::cerr << "[ VULKAN ] ERROR: Invalid memory type index!" << std::endl;
    //     return VK_RESULT_MAX_ENUM;
    // }

    // result = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, &indexDeviceMemory);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to allocate memory! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // result = vkBindBufferMemory(device, indexBuffer, indexDeviceMemory, 0);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to attach the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // // index data copy from staging
    // bufferCreateInfo.size = sizeof indices;
    // bufferCreateInfo.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    // result = vkCreateBuffer(device, &bufferCreateInfo, nullptr, &stagingBuffer);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to create a buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // vkGetBufferMemoryRequirements(device, stagingBuffer, &memoryRequirements);
    // memoryAllocateInfo.allocationSize = memoryRequirements.size;
    // memoryAllocateInfo.memoryTypeIndex = UINT32_MAX;
    // desiredMemoryProperties = VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    // for (size_t i = 0; i < physicalDeviceMemoryProperties.memoryTypeCount; i++) {
    //     if ((memoryRequirements.memoryTypeBits & 1 << i) && ((physicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & desiredMemoryProperties) == desiredMemoryProperties)) {
    //         memoryAllocateInfo.memoryTypeIndex = i;
    //         break;
    //     }
    // }
    // if (memoryAllocateInfo.memoryTypeIndex >= physicalDeviceMemoryProperties.memoryTypeCount) {
    //     std::cerr << "[ VULKAN ] ERROR: Invalid memory type index!" << std::endl;
    //     return VK_RESULT_MAX_ENUM;
    // }

    // result = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, &stagingDeviceMemory);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to allocate memory! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // result = vkBindBufferMemory(device, stagingBuffer, stagingDeviceMemory, 0);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to attach the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // result = vkMapMemory(device, stagingDeviceMemory, 0, sizeof indices, 0, &stagingData);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to map the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // memcpy(stagingData, &indices, sizeof indices);

    // vkUnmapMemory(device, stagingDeviceMemory);

    // result = vkAllocateCommandBuffers(device, &commandBufferAllocateInfo, &transferCommandBuffer);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to allocate command buffers! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // result = vkBeginCommandBuffer(transferCommandBuffer, &transferCommandBufferBeginInfo);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to begin a command buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // copyRegion = { 0, 0, sizeof indices };
    // vkCmdCopyBuffer(transferCommandBuffer, stagingBuffer, indexBuffer, 1, &copyRegion);

    // result = vkEndCommandBuffer(transferCommandBuffer);
    // if (result != VK_SUCCESS) {
    //     std::cerr << "[ VULKAN ] ERROR: Failed to end a command buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
    //     return result;
    // }

    // vkFreeMemory(device, stagingDeviceMemory, nullptr);
    // stagingDeviceMemory = VK_NULL_HANDLE;
    // vkDestroyBuffer(device, stagingBuffer, nullptr);
    // stagingBuffer = VK_NULL_HANDLE;

    VkFence transferFence;
    VkFenceCreateInfo transferFenceCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO
    };
    result = vkCreateFence(device, &transferFenceCreateInfo, nullptr, &transferFence);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a fence! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkSubmitInfo transferSubmitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &transferCommandBuffer
    };
    result = vkQueueSubmit(graphicsQueue, 1, &transferSubmitInfo, transferFence);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to submit the command buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
        vkWaitForFences(device, 1, &transferFence, false, UINT64_MAX);
        return result;
    }

    // uniform buffer
    uniform descriptorConstants;
    glm::mat4 model(1.0f);
    glm::mat4 view(1.0f);
    glm::mat4 proj(1.0f);

    model = glm::scale(model, glm::vec3(0.5f));
    proj = FlipVertical(glm::infinitePerspectiveLH(glm::radians(fov), float(windowSize.width) / float(windowSize.height), 0.1f));

    descriptorConstants.model = model;
    descriptorConstants.proj = proj;

    VkBuffer uniformBuffer;
    bufferCreateInfo.size = sizeof descriptorConstants;
    bufferCreateInfo.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT;
    result = vkCreateBuffer(device, &bufferCreateInfo, nullptr, &uniformBuffer);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkDeviceMemory uniformDeviceMemory;
    vkGetBufferMemoryRequirements(device, uniformBuffer, &memoryRequirements);
    memoryAllocateInfo.allocationSize = memoryRequirements.size;
    memoryAllocateInfo.memoryTypeIndex = UINT32_MAX;
    desiredMemoryProperties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT | VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT;
    for (size_t i = 0; i < physicalDeviceMemoryProperties.memoryTypeCount; i++) {
        if ((memoryRequirements.memoryTypeBits & 1 << i) && ((physicalDeviceMemoryProperties.memoryTypes[i].propertyFlags & desiredMemoryProperties) == desiredMemoryProperties)) {
            memoryAllocateInfo.memoryTypeIndex = i;
            break;
        }
    }
    if (memoryAllocateInfo.memoryTypeIndex >= physicalDeviceMemoryProperties.memoryTypeCount) {
        std::cerr << "[ VULKAN ] ERROR: Invalid memory type index!" << std::endl;
        return VK_RESULT_MAX_ENUM;
    }

    result = vkAllocateMemory(device, &memoryAllocateInfo, nullptr, &uniformDeviceMemory);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to allocate memory! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    result = vkBindBufferMemory(device, uniformBuffer, uniformDeviceMemory, 0);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to attach the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    // uniform data can directly write by CPU
    void* uniformData;
    result = vkMapMemory(device, uniformDeviceMemory, 0, sizeof descriptorConstants, 0, &uniformData);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to map the memory! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkDescriptorPool descriptorPool;
    VkDescriptorPoolSize descriptorPoolSize = { VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER, 1 };
    VkDescriptorPoolCreateInfo descriptorPoolCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
        .maxSets = 1,
        .poolSizeCount = 1,
        .pPoolSizes = &descriptorPoolSize
    };
    result = vkCreateDescriptorPool(device, &descriptorPoolCreateInfo, nullptr, &descriptorPool);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create descriptor pool! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkDescriptorSet descriptorSet;
    VkDescriptorSetAllocateInfo descriptorSetAllocateInfo = {
        .sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
        .descriptorPool = descriptorPool,
        .descriptorSetCount = 1,
        .pSetLayouts = &descriptorSetLayout
    };
    result = vkAllocateDescriptorSets(device, &descriptorSetAllocateInfo, &descriptorSet);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to allocate descriptor set! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkClearValue clearValues[2] = {
        { .color = { 1.0f, 1.0f, 1.0f, 1.0f }},
        { .depthStencil = { 1.0f, 0 } }
    };

    // synchronizaion
    VkFence fence;
    VkFenceCreateInfo fenceCreateInfo = {};

    fenceCreateInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceCreateInfo.flags = 0;
    result = vkCreateFence(device, &fenceCreateInfo, nullptr, &fence);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a fence! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    VkSemaphore semaphoreImage;
    VkSemaphore semaphoreRendering;
    VkSemaphoreCreateInfo semaphoreCreateInfo = {};
    VkPipelineStageFlags waitDstStage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;

    semaphoreCreateInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    result = vkCreateSemaphore(device, &semaphoreCreateInfo, nullptr, &semaphoreImage);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a semaphore! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }
    result = vkCreateSemaphore(device, &semaphoreCreateInfo, nullptr, &semaphoreRendering);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to create a semaphore! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    uint32_t currentImageIndex = 0;
    while (!glfwWindowShouldClose(pWindow)) {
        GLfloat currentTime = glfwGetTime();
        deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        glfwPollEvents();
        do_movement();

        while (glfwGetWindowAttrib(pWindow, GLFW_ICONIFIED))
            glfwWaitEvents();
        
        result = vkAcquireNextImageKHR(device, swapchain, UINT64_MAX, semaphoreImage, VK_NULL_HANDLE, &currentImageIndex);
        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            std::cout << "[ VULKAN ] WARN: need to recreate swapchain..." << std::endl;
            return 0;
        } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            std::cerr << "[ VULKAN ] ERROR: Failed to acquire swapchain image! Error code: " << static_cast<int32_t>(result) << std::endl;
            return -1;
        }

        // update view matrix
        descriptorConstants.view = camera.GetViewMatrix();

        memcpy(uniformData, &descriptorConstants, sizeof descriptorConstants);

        VkDescriptorBufferInfo descriptorBufferInfo = { uniformBuffer, 0, VK_WHOLE_SIZE };
        VkWriteDescriptorSet writeDescriptorSet = {
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = descriptorSet,
            .dstBinding = 0,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo = &descriptorBufferInfo
        };
        vkUpdateDescriptorSets(device, 1, &writeDescriptorSet, 0, nullptr);

        // render command
        VkCommandBufferBeginInfo commandBufferBeginInfo = {
            .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
            .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT
        };
        result = vkBeginCommandBuffer(commandBuffer, &commandBufferBeginInfo);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to begin a command buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }

        VkRenderPassBeginInfo renderPassBeginInfo = {
            .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
            .renderPass = renderPass,
            .framebuffer = framebuffers[currentImageIndex],
            .renderArea = { {}, windowSize },
            .clearValueCount = 2,
            .pClearValues = clearValues
        };
        vkCmdBeginRenderPass(commandBuffer, &renderPassBeginInfo, VK_SUBPASS_CONTENTS_INLINE);

        VkDeviceSize offset = 0;
        vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipeline);
        vkCmdBindVertexBuffers(commandBuffer, 0, 1, &vertexBuffer, &offset);
        // vkCmdBindIndexBuffer(commandBuffer, indexBuffer, 0, VK_INDEX_TYPE_UINT16);
        vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, pipelineLayout, 0, 1, &descriptorSet, 0, nullptr);
        // vkCmdDrawIndexed(commandBuffer, 36, 1, 0, 0, 0);
        vkCmdDraw(commandBuffer, 36, 1, 0, 0);

        vkCmdEndRenderPass(commandBuffer);

        result = vkEndCommandBuffer(commandBuffer);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to end a command buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }

        VkSubmitInfo submitInfo = {
            .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &semaphoreImage,
            .pWaitDstStageMask = &waitDstStage,
            .commandBufferCount = 1,
            .pCommandBuffers = &commandBuffer,
            .signalSemaphoreCount = 1,
            .pSignalSemaphores = &semaphoreRendering
        };
        result = vkQueueSubmit(graphicsQueue, 1, &submitInfo, fence);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to submit the command buffer! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }

        VkPresentInfoKHR presentInfo = {
            .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
            .waitSemaphoreCount = 1,
            .pWaitSemaphores = &semaphoreRendering,
            .swapchainCount = 1,
            .pSwapchains = &swapchain,
            .pImageIndices = &currentImageIndex
        };
        result = vkQueuePresentKHR(presentationQueue, &presentInfo);
        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            std::cout << "[ VULKAN ] WARN: need to recreate swapchain..." << std::endl;
            return 0;
        } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
            std::cerr << "[ VULKAN ] ERROR: Failed to queue image for presentation! Error code: " << static_cast<int32_t>(result) << std::endl;
            return -1;
        }

        result = vkWaitForFences(device, 1, &fence, false, UINT64_MAX);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to wait for fence! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }

        result = vkResetFences(device, 1, &fence);
        if (result != VK_SUCCESS) {
            std::cerr << "[ VULKAN ] ERROR: Failed to reset fence! Error code: " << static_cast<int32_t>(result) << std::endl;
            return result;
        }
    }

    vkUnmapMemory(device, uniformDeviceMemory);

    result = vkDeviceWaitIdle(device);
    if (result != VK_SUCCESS) {
        std::cerr << "[ VULKAN ] ERROR: Failed to wait for device to be idle! Error code: " << static_cast<int32_t>(result) << std::endl;
        return result;
    }

    glfwTerminate();

    return 0;
}