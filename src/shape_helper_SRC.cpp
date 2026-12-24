#include <vector>
#include <stdexcept>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "vk_helper.hpp"
#include "shape_helper.hpp"
using namespace std;
using namespace vkhelper;

namespace shape{
    // sets the geometry of a shape
    void Shape::set(const Mesh& mesh){
        local_vertices = mesh.local_vertices;
        vertex_count = static_cast<uint32_t>(local_vertices.size());
    }

    // add to the global buffer
    void Shape::add(vector<Vertex>& vertices){
        first_vertex = static_cast<uint32_t>(vertices.size());
        vertices.insert(
            vertices.end(),
            local_vertices.begin(),
            local_vertices.end()
        );

        vertex_count = static_cast<uint32_t>(local_vertices.size());
    }

    // calculte the model view projection (MVP) matrix
    PushConstants Shape::get_push_constants(
        const glm::mat4& view,
        const glm::mat4& projection
    ) const {
        glm::mat4 model = glm::mat4(1.0f);

        // translation
        model = glm::translate(
            model,
            position
        );

        // rotation
        model = glm::rotate(
            model,
            rotation.x,
            glm::vec3(1.0f, 0.0f, 0.0f)
        );

        model = glm::rotate(
            model,
            rotation.y,
            glm::vec3(0.0f, 1.0f, 0.0f)
        );

        model = glm::rotate(
            model,
            rotation.z,
            glm::vec3(0.0f, 0.0f, 1.0f)
        );
        
        // scale
        model = glm::scale(
            model,
            scale 
        );

        // calculate MVP
        PushConstants result{};
        result.model = model;
        result.mvp = projection * view * model;

        return result;
    }

    void Mesh::set(
        const vector<glm::vec3>& positions,
        const vector<glm::vec4>& colours,
        const std::vector<glm::vec3>& normals
    ){
        if (positions.empty() || positions.size() % 3 != 0){
            throw invalid_argument("Positions must contain complete triangles");
        }

        if (
            colours.size() != 1 &&
            colours.size() != positions.size() / 3 &&
            colours.size() != positions.size()
        ){
            throw invalid_argument("Invalid number of colours");
        }

        if (!normals.empty() && normals.size() != positions.size()){
            throw invalid_argument("Invalid number of normals");
        }

        local_vertices.clear();
        for (size_t i = 0; i < positions.size(); i++){
            glm::vec4 colour;

            if (colours.size() == 1){
                colour = colours[0];
            } else if (colours.size() == positions.size() / 3){
                colour = colours[i / 3];
            } else {
                colour = colours[i];
            }

            glm::vec3 normal;
            if (!normals.empty()){
                normal = glm::normalize(normals[i]);
            } else {
                // calculate the normal for this triangle
                size_t triangle_start = (i / 3) * 3;

                glm::vec3 edge1 = positions[triangle_start + 1] - positions[triangle_start];
                glm::vec3 edge2 = positions[triangle_start + 2] - positions[triangle_start];

                normal = glm::normalize(
                    glm::cross(edge1, edge2)
                );
            }

            // create and add the vertex
            local_vertices.push_back({
                positions[i].x,
                positions[i].y,
                positions[i].z,

                colour.r,
                colour.g,
                colour.b,
                colour.a,

                normal.x,
                normal.y,
                normal.z
            });
        }
    }
};