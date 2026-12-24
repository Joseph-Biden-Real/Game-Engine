#version 450

// inputs from vertex shader
layout(location = 0) in vec4 frag_colour;
layout(location = 1) in vec3 frag_position;
layout(location = 2) in vec3 frag_normal;

// output
layout(location = 0) out vec4 out_colour;

// lighting uniform buffer
layout(set = 0, binding = 0) uniform LightingUBO{
    vec4 light_position;
    vec4 light_colour;

    // x = intensity
    // y = constant
    // z = linear
    // w = quadratic
    vec4 light_parameters;
    vec4 camera_position;
} lighting;

void main(){
    // surface normal
    vec3 normal = normalize(frag_normal);

    // light direction
    vec3 light_direction = lighting.light_position.xyz - frag_position;
    float distance_to_light = length(light_direction);
    light_direction = normalize(light_direction);

    // camera direction
    vec3 view_direction = normalize(lighting.camera_position.xyz - frag_position);

    // ambient lighting
    float ambient_strength = 0.15;
    vec3 ambient = ambient_strength * lighting.light_colour.rgb;

    // diffuse lighting
    float diffuse_strength = max(dot(normal, light_direction), 0.0);
    vec3 diffuse = diffuse_strength * lighting.light_colour.rgb;

    // specular lighting
    vec3 reflection_direction = reflect(-light_direction, normal);
    float specular_strength = pow(
        max(dot(view_direction, reflection_direction), 0.0),
        32.0
    );

    vec3 specular = 0.5 * specular_strength * lighting.light_colour.rgb;

    // attenuation
    float constant = lighting.light_parameters.y;
    float linear = lighting.light_parameters.z;
    float quadratic = lighting.light_parameters.w;
    float attenuation = 1.0 / (
        constant + 
        linear * distance_to_light +
        quadratic * distance_to_light * distance_to_light
    );

    // intensity
    float intensity = lighting.light_parameters.x;

    // calculate final lighting
    vec3 lighting_result = ambient + attenuation * intensity * (diffuse + specular);

    // apply lighting to object colour
    vec3 final_colour = frag_colour.rgb * lighting_result;

    out_colour = vec4(
        final_colour,
        frag_colour.a
    );
}