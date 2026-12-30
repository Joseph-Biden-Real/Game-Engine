#define GLFW_INCLUDE_VULKAN
#include <iostream>
#include <glm\glm.hpp>
#include "vk_helper.hpp"
#include "shape_helper.hpp"
#include "lighting_helper.hpp"
using namespace std;
using namespace vkhelper;
using namespace lighting;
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

        // lighting
        create_descriptor_set_layout();
        create_lighting_resources();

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

        Shape pyramid_shape;
        pyramid_shape.set(pyramid);
        pyramid_shape.position = {2.5f, 0.0f, 0.0f};
        shapes.push_back(pyramid_shape);

        for (Shape& current : shapes){
            current.add(vertices);
        }

        create_vertex_buffer();

        Shape new_shape;
        new_shape.set(pyramid);
        new_shape.position = {-2.5f, 0.0f, 0.0f};
        new_shape.scale = glm::vec3(0.5f);
        add_shape(shapes, new_shape);

        // this is the position of the camera in world space
        glm::vec3 camera_position = {0.0f, 0.0f, 5.0f};

        // this is where the camera is looking
        glm::vec3 camera_target = {0.0f, 0.0f, 0.0f};

        // this is what axis is up
        glm::vec3 up = {0.0f, 1.0f, 0.0f};
        set_camera(camera_position, camera_target, up);

        
        // create point light
        lighting::Light main_light;
        main_light.type = lighting::LightType::POINT;
        main_light.position = glm::vec3(
            0.0f,
            0.0f,
            3.0f
        );

        main_light.colour = glm::vec3(
            1.0f,
            1.0f,
            1.0f  
        );

        main_light.intensity = 1.0f;
        main_light.constant = 1.0f;
        main_light.linear = 0.09f;
        main_light.quadratic = 0.032f;

        update_lighting_buffer(main_light);

        create_command_buffers();
        create_sync_object();

        // main loop that stays open until the window closes
        main_loop(
            shapes,
            [&](float delta){
                // rotate every shape
                for (Shape& current_shape : shapes){
                    current_shape.rotation.x += 0.7f * delta;
                    current_shape.rotation.y += 1.0f * delta;
                }
            },
            [&](){
                
            }
        );

        // destroy everything
        cleanup();
    } catch (const exception& e){
        cerr << e.what() << "\n";
        return EXIT_FAILURE;
    }

    cout << "Ended program" << endl;
    return EXIT_SUCCESS;
}
