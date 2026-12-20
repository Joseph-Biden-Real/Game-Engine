#define GLFW_INCLUDE_VULKAN
#include <iostream>
#include <glm\glm.hpp>
#include "vk_helper.hpp"
#include "shape_helper.hpp"
using namespace std;
using namespace vkhelper;
using namespace shape;

// the problem is that if anything is behing a vertex group the furthest forward vertex group "vanishes"
// so there are no "solid" objects only "transparent"


// window size
constexpr uint32_t width  = 1920;
constexpr uint32_t height = 1080;

int main() {
    cout << "Started program" << endl;

    try{
        // pipeline
        init_window(width, height);
        create_instance();
        create_surface();
        pick_physical_device();
        find_queue_family();
        create_logical_device();
        create_swap_chain(height, width);
        create_image_views();
        create_depth_resources();
        create_render_pass();
        create_graphics_pipeline("C:\\Game-Engine\\built_shaders\\vert.spv", "C:\\Game-Engine\\built_shaders\\frag.spv");
        create_framebuffers();
        create_command_pool();

        Cube cube;
        cube.position = glm::vec3(0.0f, 0.0f, 0.0f);
        cube.rotation = glm::vec3(0.0f);
        cube.scale    = glm::vec3(1.0f);
        cube.add(vertices);

        create_vertex_buffer();

        // this is the position of the camera in world space
        glm::vec3 camera_position = {0.0f, 0.0f, 5.0f};

        // this is where the camera is looking
        glm::vec3 camera_target = {0.0f, 0.0f, 0.0f};

        // this is what axis is up
        glm::vec3 up = {0.0f, 1.0f, 0.0f};

        set_camera(camera_position, camera_target, up);

        create_command_buffers();
        create_sync_object();

        // main loop that stays open until the window closes
        main_loop(cube);

        // destroy everything
        cleanup();
    } catch (const exception& e){
        cerr << e.what() << "\n";
    }

    cout << "Ended program" << endl;
}
