#pragma once
#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "vk_helper.hpp"

namespace shape{
    struct Mesh{
        // mesh vertices
        std::vector<vkhelper::Vertex> local_vertices;

        void set(
            const std::vector<glm::vec3>& positions,
            const std::vector<glm::vec4>& colours,
            const std::vector<glm::vec3>& normals = {}
        );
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
        void set(const Mesh& mesh);

        // add the shape to the global vertex buffer
        void add(std::vector<vkhelper::Vertex>& verticees);

        // calculate transformation matrix
        vkhelper::PushConstants get_push_constants(
            const glm::mat4& view,
            const glm::mat4& projection
        ) const;
    };
};