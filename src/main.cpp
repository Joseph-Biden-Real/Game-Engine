#define GLFW_INCLUDE_VULKAN
#include <iostream>
#include <glm\glm.hpp>
#include "vk_helper.hpp"
#include "shape_helper.hpp"
using namespace std;
using namespace vkhelper;
using namespace shape;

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
        create_graphics_pipeline(
            "C:\\Game-Engine\\built_shaders\\vert.spv", "C:\\Game-Engine\\built_shaders\\frag.spv"
        );      
        
        create_framebuffers();
        create_command_pool();

        // craete shapes
        vector<Shape> shapes;

        // pyramid
        Mesh pyramid;
        pyramid.set(
            {
                // front
                { -1, -1,  1 },
                {  1, -1,  1 },
                {  0,  1,  0 },

                // right
                {  1, -1,  1 },
                {  1, -1, -1 },
                {  0,  1,  0 },

                // back
                {  1, -1, -1 },
                { -1, -1, -1 },
                {  0,  1,  0 },

                // left
                { -1, -1, -1 },
                { -1, -1,  1 },
                {  0,  1,  0 },

                // bottom
                { -1, -1, -1 },
                {  1, -1, -1 },
                {  1, -1,  1 },

                { -1, -1, -1 },
                {  1, -1,  1 },
                { -1, -1,  1 }
            },
            {
                { 1, 0, 0, 1.0f },
                { 0, 1, 0, 1.0f },
                { 0, 0, 1, 1.0f },
                { 1, 1, 0, 1.0f },
                { 1, 0, 1, 1.0f },
                { 0, 1, 1, 1.0f }
            }
        );

        // pyramid.position = { 0, 0, 0};
        // pyramid.scale = {1, 1, 1};
        
        // // this is important as it adds the shape to the vertices
        // pyramid.add(vertices);
        // shapes.push_back(pyramid);

        Shape shape_1;
        shape_1.set(pyramid);
        shape_1.position = {2.5, 0, 0};
        shape_1.scale = {1, 1, 1};
        shape_1.add(vertices);
        shapes.push_back(shape_1);

        Shape shape_2;
        shape_2.set(pyramid);
        shape_2.position = {-2.5f, 0, 0};
        shape_2.scale = {0.5f, 0.5f, 0.5f};
        shape_2.add(vertices);
        shapes.push_back(shape_2);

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
        main_loop(shapes);

        // destroy everything
        cleanup();
    } catch (const exception& e){
        cerr << e.what() << "\n";
    }

    cout << "Ended program" << endl;
}
