#ifndef VK_HELPER_HPP
#define VK_HELPER_HPP

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>
#include <vector>
#include <glm/glm.hpp>
#include <string>
#include <functional>
#include "lighting_helper.hpp"

// forward declaration
namespace shape{
    struct Shape;
};

namespace vkhelper{
    // graphics queue family
    extern std::vector<const char*> device_exstensions;
    extern uint32_t graphics_queue_family;

    // window
    extern GLFWwindow* window;

    // instance
    extern VkInstance instance;

    // surface
    extern VkSurfaceKHR surface;

    // GPU 
    extern VkPhysicalDevice physical_device;
    extern VkDevice device;
    extern VkQueue graphics_queue;

    // queue
    extern VkQueue present_queue;

    // swap chain
    extern VkSwapchainKHR swap_chain;

    // images
    extern std::vector<VkImage> swap_chain_images;
    extern std::vector<VkImageView> swap_chain_image_views;

    extern VkImage depth_image;
    extern VkDeviceMemory depth_image_memory;
    extern VkImageView depth_image_view;

    extern VkFormat swap_chain_image_format;
    extern VkExtent2D swap_chain_extent;

    extern std::vector<VkFramebuffer> swap_chain_framebuffers;
    extern VkRenderPass render_pass;

    extern VkPipelineLayout pipeline_layout;
    extern VkPipeline graphics_pipeline;

    extern VkCommandPool command_pool;
    extern std::vector<VkCommandBuffer> command_buffers;

    extern VkBuffer vertex_buffer;
    extern VkDeviceMemory vertex_buffer_memory;

    extern VkSemaphore image_available_semaphore;
    extern VkSemaphore render_finished_semaphore;

    extern VkFence in_flight_fence;

    extern VkDescriptorSetLayout descriptor_set_layout;
    extern VkDescriptorPool descriptor_pool;
    extern VkDescriptorSet descriptor_set;

    extern VkBuffer lighting_uniform_buffer;
    extern VkDeviceMemory lighting_uniform_buffer_memory;

    struct Vertex{
        // position
        float x;
        float y;
        float z;

        // colour
        float r;
        float g;
        float b;
        float a;

        // normal
        float nx;
        float ny;
        float nz;
    };

    // global vertices
    extern std::vector<Vertex> vertices;

    // camera
    extern glm::vec3 camera_position;
    extern glm::vec3 camera_target;
    extern glm::vec3 up;

    struct PushConstants{
        glm::mat4 mvp;
        glm::mat4 model;
    };

    struct LightingUBO{
        glm::vec4 light_position;
        glm::vec4 light_colour;

        // x = intensity
        // y = constant attenuation
        // z = linear attenuation
        // w = quadratic attenuation
        glm::vec4 light_parameters;
        glm::vec4 camera_position;
    };

    struct SwapChainSupportDetails{
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> present_modes;
    };

    SwapChainSupportDetails query_swap_chain_support(VkPhysicalDevice device);

    VkSurfaceFormatKHR choose_swap_surface_format(const std::vector<VkSurfaceFormatKHR>& formats);

    VkPresentModeKHR choose_swap_present_mode(const std::vector<VkPresentModeKHR>& modes);

    uint32_t find_memory_type(uint32_t type_filter, VkMemoryPropertyFlags properties);

    // creates the window
    void init_window(const uint32_t &width, const uint32_t &height);

    // destroy all passed in parameters
    void cleanup();
    
    // main loop that the window does
    // this uses a call back so that the actual frame to frame function can be determined by the caller
    // render handles render preperations e.g. lighting updates
    void main_loop(
        std::vector<shape::Shape>& shapes,
        const std::function<void(float)>& update,
        const std::function<void()>& render
    );

    // create the vulkan instance
    void create_instance();

    // create the vulkan surface
    void create_surface();

    // rate the device
    // int rate_device_suitability(VkPhysicalDevice device);

    // pick the physical device
    void pick_physical_device();

    // i genuinely have no idea what this is for
    void find_queue_family();

    // i think this creates the software layer on teh GPU
    void create_logical_device();

    // the swap chain holds normally 3 images
    // 1 is being rendered by the GPU
    // another is being displayeed on screen
    // and the last one isn't rendered yet so that the GPU always stays busy
    // this creates the swap chain
    void create_swap_chain(uint32_t height, uint32_t width);

    // this creates the image views
    void create_image_views();
    void create_depth_resources();
    void create_render_pass();
    VkShaderModule create_shader_module(const std::vector<char>& code);
    void create_graphics_pipeline(const std::string& vert_path, const std::string& frag_path);
    void create_framebuffers();
    void create_command_pool();
    std::vector<Vertex> pull_vertices();

    // there needs to be at least one vertex in the global vertices for the bufferto be created
    void create_vertex_buffer();

    void create_command_buffers();
    void create_sync_object();
    void draw_frame(std::vector<shape::Shape>& shapes);
    void record_command_buffer(VkCommandBuffer command_buffer, uint32_t image_index, std::vector<shape::Shape>& shapes);

    // this is the camera is location / where it is looking
    glm::mat4 get_view_matrix(glm::vec3& camera_position, glm::vec3& camera_target, glm::vec3 up);

    glm::mat4 get_projection_matrix();
    void set_camera(glm::vec3 camera_position_, glm::vec3 camera_target_, glm::vec3 up_);

    // this recreates the vertex buffer so that changes to global vertex list can be rendered
    void update_vertex_buffer();

    // scene management
    void add_shape(
        std::vector<shape::Shape>& shapes,
        shape::Shape new_shape
    );

    // lighting
    void create_descriptor_set_layout();
    void create_lighting_resources();
    void update_lighting_buffer(const lighting::Light& light);
};

#endif