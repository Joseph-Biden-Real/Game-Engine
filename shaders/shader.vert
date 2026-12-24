#version 450 

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec4 in_colour;
layout(location = 2) in vec3 in_normal;

// push constants
layout(push_constant) uniform PushConstants{
    mat4 mvp;
    mat4 model;
} pc;

// outputs
layout(location = 0) out vec4 frag_colour;
layout(location = 1) out vec3 frag_position;
layout(location = 2) out vec3 frag_normal;

void main(){
    // calculate world position
    vec4 world_position = pc.model * vec4(in_position, 1.0);
    frag_position = world_position.xyz;

    // transform normals correctly
    mat3 normal_matrix = transpose(inverse(mat3(pc.model)));
    frag_normal = normalize(normal_matrix * in_normal);

    // calculate final vertex position
    gl_Position = pc.mvp * vec4(in_position, 1.0);

    // pass colour
    frag_colour = in_colour;
}