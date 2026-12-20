#include <vector>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "vk_helper.hpp"
#include "shape_helper.hpp"
using namespace std;
using namespace vkhelper;

namespace shape{
    // this is just a starter value to see if it works
    void Cube::add(vector<Vertex>& vertices){
        first_vertex = static_cast<uint32_t>(vertices.size());

        // front
        vertices.push_back({
            -1, -1, 1, 255, 0, 0
        });

        vertices.push_back({
            1, -1, 1, 0, 255, 0
        });

        vertices.push_back({
            1, 1, 1, 0, 0, 255
        });

        vertices.push_back({
            -1, -1, 1, 1, 0, 0
        });

        vertices.push_back({
            1, 1, 1, 0, 0, 1
        });

        vertices.push_back({
            -1, 1, 1, 1, 1, 0
        });

        // back
        vertices.push_back({
            1, -1, -1, 1, 0, 0
        });

        vertices.push_back({
            -1, -1, -1, 0, 1, 0
        });

        vertices.push_back({
            -1,  1, -1, 0, 0, 1
        });

        vertices.push_back({
            1, -1, -1, 1, 0, 0
        });

        vertices.push_back({
            -1,  1, -1, 0, 0, 1
        });

        vertices.push_back({
            1,  1, -1, 1, 1, 0
        });

        // left
        vertices.push_back({
            -1, -1, -1, 1, 0, 0
        });

        vertices.push_back({
            -1, -1,  1, 0, 1, 0
        });

        vertices.push_back({
            -1,  1,  1, 0, 0, 1
        });

        vertices.push_back({
            -1, -1, -1, 1, 0, 0
        });

        vertices.push_back({
            -1,  1,  1, 0, 0, 1
        });

        vertices.push_back({
            -1,  1, -1, 1, 1, 0
        });

        // right
        vertices.push_back({
            1, -1,  1, 1, 0, 0
        });

        vertices.push_back({
            1, -1, -1, 0, 1, 0
        });

        vertices.push_back({
            1,  1, -1, 0, 0, 1
        });

        vertices.push_back({
            1, -1,  1, 1, 0, 0
        });

        vertices.push_back({
            1,  1, -1, 0, 0, 1
        });

        vertices.push_back({
            1,  1,  1, 1, 1, 0
        });

        // top
        vertices.push_back({
            -1,  1,  1, 1, 0, 0
        });

        vertices.push_back({
            1,  1,  1, 0, 1, 0
        });

        vertices.push_back({
            1,  1, -1, 0, 0, 1
        });

        vertices.push_back({
            -1,  1,  1, 1, 0, 0
        });

        vertices.push_back({
            1,  1, -1, 0, 0, 1
        });

        vertices.push_back({
            -1,  1, -1, 1, 1, 0
        });

        // bottom
        vertices.push_back({
            -1, -1, -1, 1, 0, 0
        });

        vertices.push_back({
            1, -1, -1, 0, 1, 0
        });

        vertices.push_back({
            1, -1,  1, 0, 0, 1
        });

        vertices.push_back({
            -1, -1, -1, 1, 0, 0
        });

        vertices.push_back({
            1, -1,  1, 0, 0, 1
        });

        vertices.push_back({
            -1, -1,  1, 1, 1, 0
        });

        vertex_count = static_cast<uint32_t>(vertices.size()) - first_vertex;
    }

    PushConstants Cube::get_push_constants(const glm::mat4 view, const glm::mat4 projection) const  {
        glm::mat4 model = glm::mat4(1.0f);

        model = glm::translate(
            model,
            position
        );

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

        model = glm::scale(
            model,
            scale
        );

        vkhelper::PushConstants result{};
        result.mvp = projection * view * model;
        return result;
    }

    // sets the geometry of a shape
    void Shape::set(
        const vector<glm::vec3>& positions,
        const vector<glm::vec3>& colours
    ){
        // every three vertices form a triangle
        if (positions.empty() || positions.size() % 3 != 0){
            throw invalid_argument("Positions must contain complete triangle");
        }

        // colours can be 
        // 1 per the entire shape
        // 1 per triangle
        // 1 per vertex
        if (
            colours.size() != 1 &&
            colours.size() != positions.size() / 3 &&
            colours.size() != positions.size()
        ){
            throw invalid_argument("Invalid number of colours");
        }

        local_vertices.clear();

        // construct the vertices
        for (size_t i = 0; i < positions.size(); i++){
            glm::vec3 colour;
            if (colours.size() == 1){
                // one for the shape
                colour = colours[0];
            } else if (colours.size() == positions.size() / 3){
                // one for triange
                colour = colours[i / 3];
            } else {
                // one for vertex
                colour = colours[i];
            }

            local_vertices.push_back({
                positions[i].x,
                positions[i].y,
                positions[i].z,

                colour.r,
                colour.g,
                colour.b
            });
        }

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
        result.mvp = projection * view * model;

        return result;
    }
};