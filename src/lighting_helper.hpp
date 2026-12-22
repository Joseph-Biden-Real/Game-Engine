#pragma once
#include <glm/glm.hpp>
#include <vector>

namespace lighting{
    enum class LightType{
        DIRECTIONAL,
        POINT,
        SPOT
    };

    struct Light{
        LightType type = LightType::POINT;

        glm::vec3 position = glm::vec3(0.0f);
        glm::vec3 direction = glm::vec3(0.0f, -1.0f, 0.0f);
        glm::vec3 colour = glm::vec3(1.0f);

        float intensity = 1.0f;

        // attenuation
        float constant = 1.0f;
        float linear = 0.09f;
        float quadratic = 0.032f;

        // spotlight
        float inner_cutoff = 12.5f;
        float outer_cutoff = 17.5f;

        bool enabled = true;
    };
};