#include "vk_helper.hpp"
#include "shape_helper.hpp"
#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <stdexcept>
#include <vector>
#include <algorithm>
#include <string>
#include <fstream>
#include <cstring>
#include <functional>

using namespace std;

namespace vkhelper{
    vector<const char*> device_exstensions = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME
    };

    uint32_t graphics_queue_family = 0;

    // window
    GLFWwindow* window;

    // instance
    VkInstance instance = VK_NULL_HANDLE;

    // surface
    VkSurfaceKHR surface = VK_NULL_HANDLE;

    // GPU 
    VkPhysicalDevice physical_device = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphics_queue = VK_NULL_HANDLE;

    // swap chain
    VkSwapchainKHR swap_chain = VK_NULL_HANDLE;

    // queue
    VkQueue present_queue = VK_NULL_HANDLE;

    // images
    vector<VkImage> swap_chain_images = {};
    vector<VkImageView> swap_chain_image_views = {};

    VkImage depth_image = VK_NULL_HANDLE;
    VkDeviceMemory depth_image_memory = VK_NULL_HANDLE;
    VkImageView depth_image_view = VK_NULL_HANDLE;

    VkFormat swap_chain_image_format = VK_FORMAT_UNDEFINED;
    VkExtent2D swap_chain_extent = {
        0,
        0
    };

    VkRenderPass render_pass = VK_NULL_HANDLE;
    vector<VkFramebuffer> swap_chain_framebuffers = {};

    VkPipelineLayout pipeline_layout = VK_NULL_HANDLE;
    VkPipeline graphics_pipeline = VK_NULL_HANDLE;

    VkCommandPool command_pool = VK_NULL_HANDLE;
    vector<VkCommandBuffer> command_buffers = {};

    vector<Vertex> vertices = {};

    VkBuffer vertex_buffer = VK_NULL_HANDLE;
    VkDeviceMemory vertex_buffer_memory = VK_NULL_HANDLE;

    VkSemaphore image_available_semaphore = VK_NULL_HANDLE;
    VkSemaphore render_finished_semaphore = VK_NULL_HANDLE;

    VkFence in_flight_fence;

    VkDescriptorSetLayout descriptor_set_layout = VK_NULL_HANDLE;
    VkDescriptorPool descriptor_pool = VK_NULL_HANDLE;
    VkDescriptorSet descriptor_set = VK_NULL_HANDLE;

    VkBuffer lighting_uniform_buffer = VK_NULL_HANDLE;
    VkDeviceMemory lighting_uniform_buffer_memory = VK_NULL_HANDLE;

    glm::vec3 camera_position = glm::vec3(0.0f);
    glm::vec3 camera_target = glm::vec3(0.0f);
    glm::vec3 up = glm::vec3(0.0f);

    void init_window(const uint32_t &width, const uint32_t &height){
        if (!glfwInit()){
            throw runtime_error("Failed to initialise GLFW");
        }

        cout << "GLFH Version: " << glfwGetVersionString() << endl;

        // tell glfw that vulkan will do the rendering
        glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

        // disable resizing
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

        // create the window
        window = glfwCreateWindow(
            width,
            height,
            "Engine",
            nullptr,
            nullptr
        );

        // if the window isn't created terminate the program
        if (!window){
            throw runtime_error("Failed to create window");
        }
    }

    void cleanup(){
        // lighting resources
        vkDestroyDescriptorPool(device, descriptor_pool, nullptr);

        vkDestroyBuffer(device, lighting_uniform_buffer, nullptr);
        vkFreeMemory(device, lighting_uniform_buffer_memory, nullptr);

        vkDestroyDescriptorSetLayout(device, descriptor_set_layout, nullptr);

        // vertex buffers
        vkDestroyBuffer(device, vertex_buffer, nullptr);
        vkFreeMemory(device, vertex_buffer_memory, nullptr);

        // synchronisation
        vkDestroySemaphore(device, render_finished_semaphore, nullptr);
        vkDestroySemaphore(device, image_available_semaphore, nullptr);
        vkDestroyFence(device, in_flight_fence, nullptr);

        // command pool
        vkDestroyCommandPool(device, command_pool, nullptr);

        // framebuffers
        for (auto framebuffer : swap_chain_framebuffers){
            vkDestroyFramebuffer(device, framebuffer, nullptr);
        }

        // depth resources
        vkDestroyImageView(device, depth_image_view, nullptr);
        vkDestroyImage(device, depth_image, nullptr);
        vkFreeMemory(device, depth_image_memory, nullptr);

        // pipeline
        vkDestroyPipeline(device, graphics_pipeline, nullptr);
        vkDestroyPipelineLayout(device, pipeline_layout, nullptr);

        // render pass
        vkDestroyRenderPass(device, render_pass, nullptr);

        // image views
        for (auto image_view : swap_chain_image_views){
            vkDestroyImageView(device, image_view, nullptr);
        }

        // swapchain
        vkDestroySwapchainKHR(device, swap_chain, nullptr);

        // device
        vkDestroyDevice(device, nullptr);

        // surface
        vkDestroySurfaceKHR(instance, surface, nullptr);

        // instance
        vkDestroyInstance(instance, nullptr);

        // window
        glfwDestroyWindow(window);
        glfwTerminate();
    }

    void create_instance(){
        // print out the vulkan version
        uint32_t instance_version = 0;

        // query the version
        if (vkEnumerateInstanceVersion(&instance_version) == VK_SUCCESS){
            // decode the version using vulkan macros
            uint32_t major = VK_VERSION_MAJOR(instance_version);
            uint32_t minor = VK_VERSION_MINOR(instance_version);
            uint32_t patch = VK_VERSION_PATCH(instance_version);

            cout << "Vulkan instance version: " << major << "." << minor << "." << patch << endl;
        } else {
            // fallback to 1.0
            cout << "Vulkan instance version: 1.0.0" << endl;
        }

        VkApplicationInfo app_info{};

        app_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
        app_info.pApplicationName = "Game Engine";
        app_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);

        app_info.pEngineName = "No Engine";
        app_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);

        app_info.apiVersion = VK_API_VERSION_1_0;

        uint32_t glfw_exstension_count = 0;
        const char** glfw_exstensions = glfwGetRequiredInstanceExtensions(&glfw_exstension_count);

        VkInstanceCreateInfo create_info{};

        create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
        create_info.pApplicationInfo = &app_info;
        create_info.enabledExtensionCount = glfw_exstension_count;
        create_info.ppEnabledExtensionNames = glfw_exstensions;

        if (vkCreateInstance(&create_info, nullptr, &instance) != VK_SUCCESS){
            throw runtime_error("Failed to create Vulkan instance");
        }
    }

    void create_surface(){
        if (glfwCreateWindowSurface(instance, window, nullptr, &surface) != VK_SUCCESS){
            throw runtime_error("Failed to create a Vulkan surface");
        }
    }

    int rate_device_suitability(VkPhysicalDevice device){
        VkPhysicalDeviceProperties properties;
        vkGetPhysicalDeviceProperties(device, &properties);

        // get the memory amoutn (in mb)
        VkPhysicalDeviceMemoryProperties memory_properties{};
        vkGetPhysicalDeviceMemoryProperties(device, &memory_properties);

        int score = 0;

        // add a higher scroe if discree and not integrateed because discrete is typically better
        if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU){
            score += 1000;
        } else if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU){
            score += 100;
        }

        score += properties.limits.maxImageDimension2D;

        for (uint32_t i = 0; i < memory_properties.memoryHeapCount; i++){
            VkMemoryHeap& heap = memory_properties.memoryHeaps[i];

            cout << "\tHeap: " << i + 1 << endl;
            cout << "\tSize: " << heap.size / (1024 * 1024) << " MB" << endl;
            cout << "\tDevice local: " << ((heap.flags & VK_MEMORY_HEAP_DEVICE_LOCAL_BIT) ? "Yes" : "No") << endl;

            score += heap.size / (1024 * 1024);
        }

        return score;
    }

    void pick_physical_device(){
        uint32_t device_count = 0;

        vkEnumeratePhysicalDevices(
            instance, 
            &device_count,
            nullptr
        );

        if (device_count == 0){
            throw runtime_error("No Vulkan GPU found");
        }

        cout << "Available GPU count: " << device_count << endl;

        vector<VkPhysicalDevice> devices(device_count);
        vkEnumeratePhysicalDevices(
            instance,
            &device_count,
            devices.data()
        );

        // 0  = integrated
        // 1+ = discrete / dedicated

        // find the best GPU
        int best_score = 0;
        VkPhysicalDevice best_device = VK_NULL_HANDLE;

        for (uint32_t i = 0; i < device_count; i++){
            VkPhysicalDeviceProperties properties;
            vkGetPhysicalDeviceProperties(devices[i], &properties);

            cout << "----------------------" << endl;
            cout << "GPU " << i + 1 << ": " << endl;
            cout << "\tName: " << properties.deviceName << endl;

            int score = rate_device_suitability(devices[i]);

            cout << "\tVendor ID: " << properties.vendorID << endl;
            cout << "\tDevice ID: " << properties.deviceID << endl;
            cout << "\tType: ";

            switch (properties.deviceType){
                case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
                    cout << "Integrated GPU" << endl;
                    break;

                case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
                    cout << "Discrete GPU" << endl;
                    break;

                case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
                    cout << "Virtual GPU" << endl;
                    break;

                default:
                    cout << "Other" << endl;
                    break;
            }

            cout << "\tFitness score: " << score << endl;

            // check to see if it is the best so far
            if (score > best_score){
                best_score = score;
                best_device = devices[i];
            }
        }

        // check that we found one
        if (best_device == VK_NULL_HANDLE){
            throw runtime_error("No suitable Vulkan GPU found");
        }

        // select the GPU
        physical_device = best_device;

        VkPhysicalDeviceProperties selectedProperties;

        vkGetPhysicalDeviceProperties(physical_device, &selectedProperties);

        cout << "----------------------" << endl;
        cout << "Selected GPU: " << selectedProperties.deviceName << endl;
        cout << "Fitness score: " << best_score << endl;
    }

    void find_queue_family(){
        uint32_t queue_family_count = 0;

        // do through to get the queue family count
        vkGetPhysicalDeviceQueueFamilyProperties(
            physical_device,
            &queue_family_count,
            nullptr 
        );

        // then go through again to collect all the queues
        std::vector<VkQueueFamilyProperties> queue_families(queue_family_count);
        vkGetPhysicalDeviceQueueFamilyProperties(
            physical_device,
            &queue_family_count,
            queue_families.data()
        );

        for (uint32_t i = 0; i < queue_family_count; i++){
            VkBool32 present_support = false;
            vkGetPhysicalDeviceSurfaceSupportKHR(
                physical_device,
                i,
                surface,
                &present_support
            );

            if (
                (queue_families[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && present_support
            ){
                graphics_queue_family = i;
                return;
            }
        }

        throw std::runtime_error("No graphics queue found");
    }

    void create_logical_device(){
        float queue_priority = 1.0f;
        
        VkDeviceQueueCreateInfo queue_info{};
        queue_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
        queue_info.queueFamilyIndex = graphics_queue_family;
        queue_info.queueCount = 1;
        queue_info.pQueuePriorities = &queue_priority;

        VkDeviceCreateInfo create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
        create_info.queueCreateInfoCount = 1;
        create_info.pQueueCreateInfos = &queue_info;
        create_info.enabledExtensionCount = static_cast<uint32_t>(device_exstensions.size());
        create_info.ppEnabledExtensionNames = device_exstensions.data();

        if (vkCreateDevice(physical_device, &create_info, nullptr, &device) != VK_SUCCESS){
            throw runtime_error("failed to create logical device");
        }

        vkGetDeviceQueue(
            device,
            graphics_queue_family,
            0,
            &graphics_queue
        );

        vkGetDeviceQueue(
            device,
            graphics_queue_family,
            0,
            &present_queue
        );
    }

    SwapChainSupportDetails query_swap_chain_support(VkPhysicalDevice device){
        SwapChainSupportDetails details;
        vkGetPhysicalDeviceSurfaceCapabilitiesKHR(
            device,
            surface,
            &details.capabilities
        );

        uint32_t format_count = 0;
        vkGetPhysicalDeviceSurfaceFormatsKHR(
            device,
            surface,
            &format_count,
            nullptr
        );

        if (format_count != 0){
            details.formats.resize(format_count);
            vkGetPhysicalDeviceSurfaceFormatsKHR(
                device,
                surface,
                &format_count,
                details.formats.data()
            );
        }

        uint32_t present_mode_count = 0;
        vkGetPhysicalDeviceSurfacePresentModesKHR(
            device,
            surface,
            &present_mode_count,
            nullptr
        );

        if (present_mode_count != 0){
            details.present_modes.resize(present_mode_count);
            vkGetPhysicalDeviceSurfacePresentModesKHR(
                device,
                surface,
                &present_mode_count,
                details.present_modes.data()
            );
        }

        return details;
    }

    VkSurfaceFormatKHR choose_swap_surface_format(const vector<VkSurfaceFormatKHR>& formats){
        for (const auto& available_format : formats){
            if (available_format.format == VK_FORMAT_B8G8R8A8_SRGB && available_format.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR){
                return available_format;
            }
        }

        return formats[0];
    }

    VkPresentModeKHR choose_swap_present_mode(const vector<VkPresentModeKHR>& modes){
        for (const auto& available_mode : modes){
            if (available_mode == VK_PRESENT_MODE_MAILBOX_KHR){
                return available_mode;
            }
        }

        return VK_PRESENT_MODE_FIFO_KHR;
    }

    VkExtent2D choose_swap_extent(const VkSurfaceCapabilitiesKHR& capabilities, uint32_t height, uint32_t width){
        if (capabilities.currentExtent.width != UINT32_MAX){
            return capabilities.currentExtent;
        }

        VkExtent2D actual_extent = {
            width,
            height
        };

        actual_extent.width = clamp(
            actual_extent.width,
            capabilities.minImageExtent.width,
            capabilities.maxImageExtent.width
        );

        actual_extent.height = clamp(
            actual_extent.height,
            capabilities.minImageExtent.height,
            capabilities.maxImageExtent.height
        );

        return actual_extent;
    }

    void create_swap_chain(uint32_t height, uint32_t width){
        SwapChainSupportDetails swap_chain_support = query_swap_chain_support(physical_device);

        VkSurfaceFormatKHR surface_format = choose_swap_surface_format(swap_chain_support.formats);

        VkPresentModeKHR present_mode = choose_swap_present_mode(swap_chain_support.present_modes);

        swap_chain_extent = choose_swap_extent(swap_chain_support.capabilities, height, width);

        uint32_t image_count = swap_chain_support.capabilities.minImageCount + 1;
        if (swap_chain_support.capabilities.maxImageCount > 0 && image_count > swap_chain_support.capabilities.maxImageCount){
            image_count = swap_chain_support.capabilities.maxImageCount;
        }

        VkSwapchainCreateInfoKHR create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
        create_info.surface = surface;
        create_info.minImageCount = image_count;
        create_info.imageFormat = surface_format.format;
        create_info.imageColorSpace = surface_format.colorSpace;
        create_info.imageExtent = swap_chain_extent;
        create_info.imageArrayLayers = 1;
        create_info.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
        create_info.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
        create_info.preTransform = swap_chain_support.capabilities.currentTransform;
        create_info.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
        create_info.presentMode = present_mode;
        create_info.clipped = VK_TRUE;
        create_info.oldSwapchain = VK_NULL_HANDLE;

        if (vkCreateSwapchainKHR(device, &create_info, nullptr, &swap_chain) != VK_SUCCESS){
            throw runtime_error("Failed to create swap chain");
        }

        vkGetSwapchainImagesKHR(
            device,
            swap_chain,
            &image_count,
            nullptr
        );

        swap_chain_images.resize(image_count);

        vkGetSwapchainImagesKHR(
            device,
            swap_chain,
            &image_count,
            swap_chain_images.data()
        );

        swap_chain_image_format = surface_format.format;
    }

    void create_image_views(){
        swap_chain_image_views.resize(swap_chain_images.size());

        for (size_t i = 0; i < swap_chain_images.size(); i++){
            VkImageViewCreateInfo create_info{};
            create_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
            create_info.image = swap_chain_images[i];
            create_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
            create_info.format = swap_chain_image_format;

            create_info.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
            create_info.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
            create_info.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
            create_info.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
            
            create_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
            create_info.subresourceRange.baseMipLevel = 0;
            create_info.subresourceRange.levelCount = 1;
            create_info.subresourceRange.baseArrayLayer = 0;
            create_info.subresourceRange.layerCount = 1;

            if (vkCreateImageView(device, &create_info, nullptr, &swap_chain_image_views[i]) != VK_SUCCESS){
                throw runtime_error("Failed to create image view");
            }
        }
    }

    uint32_t find_memory_type(uint32_t type_filter, VkMemoryPropertyFlags properties){
        VkPhysicalDeviceMemoryProperties mem_properties{};

        vkGetPhysicalDeviceMemoryProperties(physical_device, &mem_properties);

        for (uint32_t i = 0; i < mem_properties.memoryTypeCount; i++){
            if ((type_filter & (1 << i)) && (mem_properties.memoryTypes[i].propertyFlags & properties) == properties){
                return i;
            }
        }

        throw std::runtime_error("Failed to find suitable memory type");
    }

    void create_depth_resources(){
        VkFormat depth_format = VK_FORMAT_D32_SFLOAT;

        VkImageCreateInfo image_info{};
        image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        image_info.imageType = VK_IMAGE_TYPE_2D;
        image_info.extent.width = swap_chain_extent.width;
        image_info.extent.height = swap_chain_extent.height;
        image_info.extent.depth = 1;
        image_info.mipLevels = 1;
        image_info.arrayLayers = 1;
        image_info.format = depth_format;
        image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
        image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        image_info.usage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        image_info.samples = VK_SAMPLE_COUNT_1_BIT;
        image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateImage(device, &image_info, nullptr, &depth_image) != VK_SUCCESS){
            throw runtime_error("Failed to create depth image");
        }

        VkMemoryRequirements mem_requirements;
        vkGetImageMemoryRequirements(
            device,
            depth_image,
            &mem_requirements
        );

        VkMemoryAllocateInfo alloc_info{};
        alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc_info.allocationSize = mem_requirements.size;
        alloc_info.memoryTypeIndex = find_memory_type(
            mem_requirements.memoryTypeBits,
            VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT
        );

        if (vkAllocateMemory(device, &alloc_info, nullptr, &depth_image_memory) != VK_SUCCESS){
            throw runtime_error("Failed to allocate depth image");
        }

        // bind the allocateed memory to the depth image
        if (vkBindImageMemory(device, depth_image, depth_image_memory, 0) != VK_SUCCESS){
            throw runtime_error("Failed to bind depth image memory");
        }

        VkImageViewCreateInfo view_info{};
        view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        view_info.image = depth_image;
        view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
        view_info.format = depth_format;
        view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
        view_info.subresourceRange.baseMipLevel = 0;
        view_info.subresourceRange.levelCount = 1;
        view_info.subresourceRange.baseArrayLayer = 0;
        view_info.subresourceRange.layerCount = 1;

        if (vkCreateImageView(device, &view_info, nullptr, &depth_image_view) != VK_SUCCESS){
            throw runtime_error("Failed to create depth image view");
        }
    }

    void create_render_pass(){
        VkAttachmentDescription colour_attachment{};
        colour_attachment.format = swap_chain_image_format;
        colour_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
        colour_attachment.format = swap_chain_image_format;
        colour_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colour_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colour_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colour_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colour_attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        colour_attachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        VkAttachmentDescription depth_attachment{};
        depth_attachment.format = VK_FORMAT_D32_SFLOAT;
        depth_attachment.samples = VK_SAMPLE_COUNT_1_BIT;
        depth_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depth_attachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depth_attachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        depth_attachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depth_attachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        depth_attachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        VkAttachmentReference colour_attachment_ref{};
        colour_attachment_ref.attachment = 0;
        colour_attachment_ref.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkAttachmentReference depth_attachment_ref{};
        depth_attachment_ref.attachment = 1;
        depth_attachment_ref.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        
        VkSubpassDescription subpass{};
        subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpass.colorAttachmentCount = 1;
        subpass.pColorAttachments = &colour_attachment_ref;
        subpass.pDepthStencilAttachment = &depth_attachment_ref;

        VkAttachmentDescription attachments[] = {
            colour_attachment,
            depth_attachment
        };

        VkRenderPassCreateInfo render_pass_info{};
        render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        render_pass_info.attachmentCount = 2;
        render_pass_info.pAttachments = attachments;
        render_pass_info.subpassCount = 1;
        render_pass_info.pSubpasses = &subpass;

        if (vkCreateRenderPass(device, &render_pass_info, nullptr, &render_pass) != VK_SUCCESS){
            throw runtime_error("Failed to create render pass");
        }
    }

    vector<char> read_file(const string& file_name){
        ifstream file(file_name, std::ios::ate | std::ios::binary);
        if (!file.is_open()){
            throw runtime_error("Failed to open file: " + file_name);
        }

        size_t file_size = static_cast<size_t>(file.tellg());
        
        vector<char> buffer(file_size);
        file.seekg(0);
        file.read(buffer.data(), file_size);
        file.close();

        return buffer;
    }

    VkShaderModule create_shader_module(const vector<char>& code){
        VkShaderModuleCreateInfo create_info{};
        create_info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        create_info.codeSize = code.size();
        create_info.pCode = reinterpret_cast<const uint32_t*>(code.data());

        VkShaderModule shader_module;
        if (vkCreateShaderModule(device, &create_info, nullptr, &shader_module) != VK_SUCCESS){
            throw runtime_error("Failed to create shader module");
        }

        return shader_module;
    }

    void create_graphics_pipeline(const string& vert_path, const string& frag_path){
        // read the shaders (compiled to SPIR-V)
        auto vert_shader_code = read_file(vert_path);
        auto frag_shader_code = read_file(frag_path);

        // create the shader modules
        VkShaderModule vert_shader_module = create_shader_module(vert_shader_code);
        VkShaderModule frag_shader_module = create_shader_module(frag_shader_code);

        VkPipelineShaderStageCreateInfo vert_shader_stage_info{};
        vert_shader_stage_info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vert_shader_stage_info.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vert_shader_stage_info.module = vert_shader_module;
        vert_shader_stage_info.pName = "main";

        VkPipelineShaderStageCreateInfo frag_shader_stage_info{};
        frag_shader_stage_info.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        frag_shader_stage_info.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        frag_shader_stage_info.module = frag_shader_module;
        frag_shader_stage_info.pName = "main";

        // vertex input
        VkVertexInputBindingDescription binding_description{};
        binding_description.binding = 0;
        binding_description.stride = sizeof(Vertex);
        binding_description.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription position_attribute{};
        position_attribute.binding = 0;
        position_attribute.location = 0;
        position_attribute.format = VK_FORMAT_R32G32B32_SFLOAT;
        position_attribute.offset = offsetof(Vertex, x);

        VkVertexInputAttributeDescription colour_attribute{};
        colour_attribute.binding = 0;
        colour_attribute.location = 1;
        colour_attribute.format = VK_FORMAT_R32G32B32A32_SFLOAT;
        colour_attribute.offset = offsetof(Vertex, r);

        VkVertexInputAttributeDescription normal_attribute{};
        normal_attribute.binding = 0;
        normal_attribute.location = 2;
        normal_attribute.format = VK_FORMAT_R32G32B32_SFLOAT;
        normal_attribute.offset = offsetof(Vertex, nx);

        VkVertexInputAttributeDescription attribute_description[] = {
            position_attribute,
            colour_attribute,
            normal_attribute
        };

        VkPipelineVertexInputStateCreateInfo vertex_input_info{};
        vertex_input_info.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertex_input_info.vertexBindingDescriptionCount = 1;
        vertex_input_info.pVertexBindingDescriptions = &binding_description;
        vertex_input_info.vertexAttributeDescriptionCount = 3;
        vertex_input_info.pVertexAttributeDescriptions = attribute_description;

        VkPipelineInputAssemblyStateCreateInfo input_assembly{};
        input_assembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        input_assembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        input_assembly.primitiveRestartEnable = VK_FALSE;

        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;

        viewport.width  = static_cast<float>(swap_chain_extent.width);
        viewport.height = static_cast<float>(swap_chain_extent.height);
        
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor{};
        scissor.offset = {0, 0};
        scissor.extent = swap_chain_extent;

        VkPipelineViewportStateCreateInfo viewport_state{};
        viewport_state.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewport_state.viewportCount = 1;
        viewport_state.pViewports = &viewport;
        viewport_state.scissorCount = 1;
        viewport_state.pScissors = &scissor;

        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.depthClampEnable = VK_FALSE;
        rasterizer.rasterizerDiscardEnable = VK_FALSE;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.lineWidth = 1.0f;
        rasterizer.cullMode = VK_CULL_MODE_NONE;
        rasterizer.frontFace = VK_FRONT_FACE_CLOCKWISE;
        rasterizer.depthBiasEnable = VK_FALSE;

        VkPipelineDepthStencilStateCreateInfo depth_stencil{};
        depth_stencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depth_stencil.depthTestEnable = VK_TRUE;
        depth_stencil.depthWriteEnable = VK_TRUE;
        depth_stencil.depthCompareOp = VK_COMPARE_OP_LESS;
        depth_stencil.depthBoundsTestEnable = VK_FALSE;
        depth_stencil.stencilTestEnable = VK_FALSE;

        VkPipelineMultisampleStateCreateInfo multisampling{};
        multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampling.sampleShadingEnable = VK_FALSE;
        multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineColorBlendAttachmentState colour_blend_attachment{};
        colour_blend_attachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        colour_blend_attachment.blendEnable = VK_TRUE;
        colour_blend_attachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        colour_blend_attachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        colour_blend_attachment.colorBlendOp = VK_BLEND_OP_ADD;
        colour_blend_attachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        colour_blend_attachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO;
        colour_blend_attachment.alphaBlendOp = VK_BLEND_OP_ADD;

        VkPipelineColorBlendStateCreateInfo colour_blending{};
        colour_blending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colour_blending.logicOpEnable = VK_FALSE;
        colour_blending.attachmentCount = 1;
        colour_blending.pAttachments = &colour_blend_attachment;

        VkPushConstantRange push_constant_range{};
        push_constant_range.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        push_constant_range.offset = 0;
        push_constant_range.size = sizeof(PushConstants);

        VkPipelineLayoutCreateInfo pipeline_layout_info{};
        pipeline_layout_info.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        
        // connect lighting descriptor layout
        pipeline_layout_info.setLayoutCount = 1;
        pipeline_layout_info.pSetLayouts = &descriptor_set_layout;

        // push constants
        pipeline_layout_info.pushConstantRangeCount = 1;
        pipeline_layout_info.pPushConstantRanges = &push_constant_range;

        if (vkCreatePipelineLayout(device, &pipeline_layout_info, nullptr, &pipeline_layout) != VK_SUCCESS){
            throw runtime_error("Failed to create pipeline layout");
        }

        VkPipelineShaderStageCreateInfo shader_stages[] = {
            vert_shader_stage_info,
            frag_shader_stage_info
        };

        VkGraphicsPipelineCreateInfo pipeline_info{};
        pipeline_info.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipeline_info.pStages = shader_stages;
        pipeline_info.stageCount = 2;
        pipeline_info.pVertexInputState = &vertex_input_info;
        pipeline_info.pInputAssemblyState = &input_assembly;
        pipeline_info.pViewportState = &viewport_state;
        pipeline_info.pRasterizationState = &rasterizer;
        pipeline_info.pMultisampleState = &multisampling;
        pipeline_info.pDepthStencilState = &depth_stencil;
        pipeline_info.pColorBlendState = &colour_blending;
        pipeline_info.layout = pipeline_layout;
        pipeline_info.renderPass = render_pass;
        pipeline_info.subpass = 0;
        
        if (vkCreateGraphicsPipelines(device, VK_NULL_HANDLE, 1, &pipeline_info, nullptr, &graphics_pipeline) != VK_SUCCESS){
            throw runtime_error("Failed to create graphics pipeline");
        }

        // destroy the shaders
        vkDestroyShaderModule(device, frag_shader_module, nullptr);
        vkDestroyShaderModule(device, vert_shader_module, nullptr);
    }

    void create_framebuffers(){
        swap_chain_framebuffers.resize(
            swap_chain_image_views.size()
        );

        for (size_t i = 0; i < swap_chain_image_views.size(); i++){
            VkImageView attachments[] = {
                swap_chain_image_views[i],
                depth_image_view
            };

            VkFramebufferCreateInfo framebuffer_info{};
            framebuffer_info.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
            framebuffer_info.renderPass = render_pass;
            framebuffer_info.attachmentCount = 2;
            framebuffer_info.pAttachments = attachments;
            framebuffer_info.width = swap_chain_extent.width;
            framebuffer_info.height = swap_chain_extent.height;
            framebuffer_info.layers = 1;

            if (vkCreateFramebuffer(device, &framebuffer_info, nullptr, &swap_chain_framebuffers[i]) != VK_SUCCESS){
                throw runtime_error("Failed to create framebuffer");
            }
        }
    }

    void create_command_pool(){
        VkCommandPoolCreateInfo pool_info{};
        pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
        pool_info.queueFamilyIndex = graphics_queue_family;
        pool_info.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;

        if (vkCreateCommandPool(device, &pool_info, nullptr, &command_pool) != VK_SUCCESS){
            throw runtime_error("Failed to create command pool");
        }
    }

    vector<Vertex> pull_vertices(){
        return vertices;
    }

    void create_vertex_buffer(){
        if (vertices.empty()){
            throw runtime_error("Cannot create vertex buffer becuase the vertex buffer is empty");
        }

        VkDeviceSize buffer_size = sizeof(Vertex) * vertices.size();

        // create the buffer
        VkBufferCreateInfo buffer_info{};
        buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer_info.size = buffer_size;
        buffer_info.usage = VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateBuffer(device, &buffer_info, nullptr, &vertex_buffer) != VK_SUCCESS){
            throw runtime_error("Failed to create vertex buffer");
        }

        // find memory requirements
        VkMemoryRequirements mem_requirements{};
        vkGetBufferMemoryRequirements(device, vertex_buffer, &mem_requirements);

        // allocate memory
        VkMemoryAllocateInfo alloc_info{};
        alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc_info.allocationSize = mem_requirements.size;
        alloc_info.memoryTypeIndex = find_memory_type(
            mem_requirements.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        );

        if (vkAllocateMemory(device, &alloc_info, nullptr, &vertex_buffer_memory) != VK_SUCCESS){
            throw runtime_error("Failed to allocate vertex buffer memory");
        }

        // connect to buffer memory
        vkBindBufferMemory(device, vertex_buffer, vertex_buffer_memory, 0);

        // copy the vertices into the buffer
        void* data;
        vkMapMemory(device, vertex_buffer_memory, 0, buffer_size, 0, &data);
        memcpy(data, vertices.data(), static_cast<size_t>(buffer_size));
        vkUnmapMemory(device, vertex_buffer_memory);
    }

    void update_vertex_buffer(){
        // wait for any execution on the GPU to finish
        vkDeviceWaitIdle(device);

        // destroy the old vertex buffer
        if (vertex_buffer != VK_NULL_HANDLE){
            vkDestroyBuffer(
                device,
                vertex_buffer,
                nullptr
            );

            vertex_buffer = VK_NULL_HANDLE;
        }

        // free the old vertex buffer memory
        if (vertex_buffer_memory != VK_NULL_HANDLE){
            vkFreeMemory(
                device,
                vertex_buffer_memory,
                nullptr
            );

            vertex_buffer_memory = VK_NULL_HANDLE;
        }

        // recreate the vertex buffer using the updated vertex list
        if (!vertices.empty()){
            create_vertex_buffer();
        }
    }

    void create_command_buffers(){
        command_buffers.resize(
            swap_chain_framebuffers.size()
        );

        VkCommandBufferAllocateInfo alloc_info{};
        alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        alloc_info.commandPool = command_pool;
        alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        alloc_info.commandBufferCount = static_cast<uint32_t>(command_buffers.size());

        if (vkAllocateCommandBuffers(device, &alloc_info, command_buffers.data()) != VK_SUCCESS){
            throw runtime_error("Failed to allocate command buffer");
        }
    }

    void create_sync_object(){
        VkSemaphoreCreateInfo semaphore_info{};
        semaphore_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        VkFenceCreateInfo fence_info{};
        fence_info.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        fence_info.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        if (vkCreateSemaphore(device, &semaphore_info, nullptr, &image_available_semaphore) != VK_SUCCESS){
            throw runtime_error("Failed to create image available semaphore");
        }

        if (vkCreateSemaphore(device, &semaphore_info, nullptr, &render_finished_semaphore) != VK_SUCCESS){
            throw runtime_error("Failed to create render finished semaphore");
        }

        if (vkCreateFence(device, &fence_info, nullptr, &in_flight_fence) != VK_SUCCESS){
            throw runtime_error("Failed to create fence");
        }
    }

    glm::mat4 get_view_matrix(){
        return glm::lookAt(
            camera_position,
            camera_target,
            up
        );
    }

    glm::mat4 get_projection_matrix(){
        float aspect_ratio = static_cast<float>(swap_chain_extent.width) / static_cast<float>(swap_chain_extent.height);

        glm::mat4 projection = glm::perspective(
            glm::radians(60.0f), // FOV
            aspect_ratio,
            0.1f, // near clipping plane
            100.0f // fat clipping plane
        );

        // glm normally generates OpenGL style y co-ordinates
        // Vulkan's viewport uses the opposite y direction
        projection[1][1] *= -1.0f;
        return projection;
    }

    void record_command_buffer(VkCommandBuffer command_buffer, uint32_t image_index, vector<shape::Shape>& shapes){
        VkCommandBufferBeginInfo begin_info{};
        begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

        if (vkBeginCommandBuffer(command_buffer, &begin_info) != VK_SUCCESS){
            throw runtime_error("Failed to begin recording command buffer");
        }

        // clear values
        VkClearValue clear_values[2]{};
        clear_values[0].color = {
            0.0f,
            0.0f,
            0.0f,
            1.0f
        };

        clear_values[1].depthStencil = {
            1.0f,
            0
        };

        // render pass
        VkRenderPassBeginInfo render_pass_info{};
        render_pass_info.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        render_pass_info.renderPass = render_pass;
        render_pass_info.framebuffer = swap_chain_framebuffers[image_index];
        render_pass_info.renderArea.offset = {0, 0};
        render_pass_info.renderArea.extent = swap_chain_extent;
        render_pass_info.clearValueCount   = 2;
        render_pass_info.pClearValues      = clear_values;

        vkCmdBeginRenderPass(
            command_buffer,
            &render_pass_info,
            VK_SUBPASS_CONTENTS_INLINE
        );

        // bind graphics pipeline
        vkCmdBindPipeline(
            command_buffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            graphics_pipeline
        );


        // bind lighting descriptor set
        vkCmdBindDescriptorSets(
            command_buffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            pipeline_layout,
            0,
            1,
            &descriptor_set,
            0,
            nullptr
        );

        // bind global vertex buffer
        VkBuffer vertex_buffers[] = {
            vertex_buffer
        };

        VkDeviceSize offsets[] = {
            0
        };

        vkCmdBindVertexBuffers(
            command_buffer,
            0,
            1,
            vertex_buffers,
            offsets
        );

        // camera matrices
        glm::mat4 view = get_view_matrix();
        glm::mat4 projection = get_projection_matrix();

        // render every shape
        for (const shape::Shape& current_shape : shapes){
            if (current_shape.vertex_count == 0){
                continue;
            }

            // calculate this shape's transformation
            PushConstants push_constants = current_shape.get_push_constants(
                view,
                projection
            );

            // send transformation to vertex shader
            vkCmdPushConstants(
                command_buffer,
                pipeline_layout,
                VK_SHADER_STAGE_VERTEX_BIT,
                0,
                sizeof(PushConstants),
                &push_constants
            );

            // draw this shape
            vkCmdDraw(
                command_buffer,
                current_shape.vertex_count,
                1,
                current_shape.first_vertex,
                0
            );
        }

        vkCmdEndRenderPass(command_buffer);
        if (vkEndCommandBuffer(command_buffer) != VK_SUCCESS){
            throw runtime_error("Failed to record command buffer");
        }
    }

    void set_camera(glm::vec3 camera_position_, glm::vec3 camera_target_, glm::vec3 up_){
        camera_position = camera_position_;
        camera_target = camera_target_;
        up = up_;
    }

    void draw_frame(vector<shape::Shape>& shapes){
        // wait for previoue frame
        vkWaitForFences(
            device,
            1,
            &in_flight_fence,
            VK_TRUE,
            UINT64_MAX
        );

        uint32_t image_index;
        VkResult result = vkAcquireNextImageKHR(
            device,
            swap_chain,
            UINT64_MAX,
            image_available_semaphore,
            VK_NULL_HANDLE,
            &image_index
        );

        if (result == VK_ERROR_OUT_OF_DATE_KHR){
            return;
        }

        if (
            result != VK_SUCCESS && 
            result != VK_SUBOPTIMAL_KHR
        ){
            throw runtime_error("Failed to acquire swapchain image");
        }

        vkResetFences(
            device,
            1,
            &in_flight_fence
        );

        vkResetCommandBuffer(
            command_buffers[image_index],
            0
        );

        record_command_buffer(
            command_buffers[image_index],
            image_index,
            shapes
        );

        // prepare submission
        VkSubmitInfo submit_info{};
        VkSemaphore wait_semaphore[] = {
            image_available_semaphore
        };

        VkPipelineStageFlags wait_stages[] = {
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT
        };

        submit_info.waitSemaphoreCount = 1;
        submit_info.pWaitSemaphores = wait_semaphore;
        submit_info.pWaitDstStageMask = wait_stages;

        // submit recorded commands
        submit_info.commandBufferCount = 1;
        submit_info.pCommandBuffers = &command_buffers[image_index];

        // signal when rendering finishes
        VkSemaphore signal_semphores[] = {
            render_finished_semaphore
        };

        submit_info.signalSemaphoreCount = 1;
        submit_info.pSignalSemaphores = signal_semphores;

        if (vkQueueSubmit(graphics_queue, 1, &submit_info, in_flight_fence) != VK_SUCCESS){
            throw runtime_error("Failed to submit draw command buffer");
        }

        // present the image
        VkPresentInfoKHR present_info{};
        present_info.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
        present_info.waitSemaphoreCount = 1;
        present_info.pWaitSemaphores = signal_semphores;

        VkSwapchainKHR swap_chains[] = {
            swap_chain
        };

        present_info.swapchainCount = 1;
        present_info.pSwapchains = swap_chains;
        present_info.pImageIndices = &image_index;
        
        VkResult present_result = vkQueuePresentKHR(present_queue, &present_info);

        if (present_result != VK_SUCCESS){
            throw runtime_error("Failed to present swapchain image");
        }
    }

    void main_loop(
        vector<shape::Shape>& shapes,
        const function<void(float)>& update,
        const function<void()>& render
    ){
        double last_time = glfwGetTime();

        while (!glfwWindowShouldClose(window)){
            // handle the window events
            glfwPollEvents();

            // calculate delta time
            double current_time = glfwGetTime();
            float delta = static_cast<float>(
                current_time - last_time
            );

            last_time = current_time;

            // execute callre defined frame activities
            if (update){
                update(delta);
            }

            // prepare rendering
            if (render){
                render();
            }

            // render all shapes
            draw_frame(shapes);
        }

        // wait for GPU operatrions to finish
        vkDeviceWaitIdle(device);
    }

    void add_shape(
        vector<shape::Shape>& shapes,
        shape::Shape new_shape
    ){
        // check that the shape actually contains vertices
        if (new_shape.local_vertices.empty()){
            throw runtime_error("Cannot add a shape without vertices");
        }

        // add the shapes vertices to the global vertices
        new_shape.add(vertices);

        // add the shape to the scene
        shapes.push_back(new_shape);

        // update the GPU vertex buffer
        update_vertex_buffer();
    }

    void create_descriptor_set_layout(){
        VkDescriptorSetLayoutBinding lighting_binding{};
        lighting_binding.binding = 0;
        lighting_binding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        lighting_binding.descriptorCount = 1;
        lighting_binding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        lighting_binding.pImmutableSamplers = nullptr;

        VkDescriptorSetLayoutCreateInfo layout_info{};
        layout_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        layout_info.bindingCount = 1;
        layout_info.pBindings = &lighting_binding;

        if (
            vkCreateDescriptorSetLayout(
                device,
                &layout_info,
                nullptr,
                &descriptor_set_layout
            ) != VK_SUCCESS
        ){
            throw runtime_error("Failed to create descriptor set layout");
        }
    }

    void create_lighting_resources(){
        VkDeviceSize buffer_size = sizeof(LightingUBO);

        // create buffer
        VkBufferCreateInfo buffer_info{};
        buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        buffer_info.size = buffer_size;
        buffer_info.usage = VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT;
        buffer_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (
            vkCreateBuffer(
                device,
                &buffer_info,
                nullptr,
                &lighting_uniform_buffer
            ) != VK_SUCCESS
        ){
            throw runtime_error("Failed to create lighting buffer");
        }

        // memory requirements
        VkMemoryRequirements mem_requirements{};
        vkGetBufferMemoryRequirements(
            device,
            lighting_uniform_buffer,
            &mem_requirements
        );

        // allocate memory
        VkMemoryAllocateInfo alloc_info{};
        alloc_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        alloc_info.allocationSize = mem_requirements.size;
        alloc_info.memoryTypeIndex = find_memory_type(
            mem_requirements.memoryTypeBits,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
        );

        if (
            vkAllocateMemory(
                device,
                &alloc_info,
                nullptr,
                &lighting_uniform_buffer_memory
            ) != VK_SUCCESS
        ){
            throw runtime_error("Failed to allocate lighting buffer memory");
        }

        // bind memory
        if (
            vkBindBufferMemory(
                device,
                lighting_uniform_buffer,
                lighting_uniform_buffer_memory,
                0
            ) != VK_SUCCESS
        ){
            throw runtime_error("Failed to bind lighting buffer memory");
        }

        // create descriptor pool
        VkDescriptorPoolSize pool_size{};
        pool_size.type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        pool_size.descriptorCount = 1;
        
        VkDescriptorPoolCreateInfo pool_info{};
        pool_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        pool_info.poolSizeCount = 1;
        pool_info.pPoolSizes = &pool_size;
        pool_info.maxSets = 1;

        if (
            vkCreateDescriptorPool(
                device,
                &pool_info,
                nullptr,
                &descriptor_pool
            ) != VK_SUCCESS
        ){
            throw runtime_error("Failed to create descriptor pool");
        }

        // allocate descriptor set
        VkDescriptorSetAllocateInfo set_info{};
        set_info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        set_info.descriptorPool = descriptor_pool;
        set_info.descriptorSetCount = 1;
        set_info.pSetLayouts = &descriptor_set_layout;

        if (
            vkAllocateDescriptorSets(
                device,
                &set_info,
                &descriptor_set 
            ) != VK_SUCCESS
        ){
            throw runtime_error("Failed to allocate descriptor set");
        }

        // connect descriptor to uniform buffer
        VkDescriptorBufferInfo buffer_descriptor{};
        buffer_descriptor.buffer = lighting_uniform_buffer;
        buffer_descriptor.offset = 0;
        buffer_descriptor.range = sizeof(LightingUBO);
        
        VkWriteDescriptorSet descriptor_write{};
        descriptor_write.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        descriptor_write.dstSet = descriptor_set;
        descriptor_write.dstBinding = 0;
        descriptor_write.dstArrayElement = 0;
        descriptor_write.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        descriptor_write.descriptorCount = 1;
        descriptor_write.pBufferInfo = &buffer_descriptor;

        vkUpdateDescriptorSets(
            device,
            1,
            &descriptor_write,
            0,
            nullptr
        );
    }

    void update_lighting_buffer(const lighting::Light& light){
        LightingUBO lighting_data{};
        lighting_data.light_position = glm::vec4(
            light.position,
            1.0f
        );

        lighting_data.light_colour = glm::vec4(
            light.colour,
            1.0f  
        );

        lighting_data.light_parameters = glm::vec4(
            light.intensity,
            light.constant,
            light.linear,
            light.quadratic
        );

        lighting_data.camera_position = glm::vec4(
            camera_position,
            1.0f
        );

        void* data = nullptr;
        vkMapMemory(
            device,
            lighting_uniform_buffer_memory,
            0,
            sizeof(LightingUBO),
            0,
            &data
        );

        memcpy(
            data,
            &lighting_data,
            sizeof(LightingUBO)
        );

        vkUnmapMemory(
            device,
            lighting_uniform_buffer_memory
        );
    }
};