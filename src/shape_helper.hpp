#pragma once
#include <vector>
#include <stdexcept>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "vk_helper.hpp"

namespace shape{
    struct Cube{
        // this is so that you can find the object in the vertex list
        uint32_t first_vertex = 0;
        uint32_t vertex_count = 0;

        glm::vec3 position = glm::vec3(0.0f);
        glm::vec3 rotation = glm::vec3(0.0f); 
        glm::vec3 scale    = glm::vec3(1.0f);

        // pass in the global vertices to ensure that they are interacting with the same vertices
        void add(std::vector<vkhelper::Vertex>& vertices);

        vkhelper::PushConstants get_push_constants(const glm::mat4 view, const glm::mat4 projection) const;
    };

    struct Shape{
        // location of the shape
        uint32_t first_vertex = 0;
        uint32_t vertex_count = 0;

        // geomerty that belongs to this shape
        std::vector<vkhelper::Vertex> local_vertices;

        // transform
        glm::vec3 position = glm::vec3(0.0f);
        glm::vec3 rotation = glm::vec3(0.0f);
        glm::vec3 scale = glm::vec3(1.0f);

        // set the geometry of the shape
        void set(
            const std::vector<glm::vec3>& positions,
            const std::vector<glm::vec3>& colours
        );

        // add the shape to the global vertex buffer
        void add(std::vector<vkhelper::Vertex>& verticees);

        // calculate transformation matrix
        vkhelper::PushConstants get_push_constants(
            const glm::mat4& view,
            const glm::mat4& projection
        ) const;
    };
};