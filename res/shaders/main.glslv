#version 330 core

layout (location = 0) in vec3 v_position;
layout (location = 1) in vec2 v_tex_coord;
layout (location = 2) in vec4 v_light;
layout (location = 3) in float v_fluid;

out vec4 a_color;
out vec2 a_tex_coord;
out float a_fluid;

uniform mat4 u_model;
uniform mat4 u_projview;
uniform vec3 u_sky_light_color;
uniform float u_gamma;
uniform float u_skylight_intensity;
uniform float u_time;

void main() {
    vec4 world_pos = u_model * vec4(v_position, 1.0);
    if (v_fluid > 0.5) {
        float speed = (v_fluid < 1.5) ? 2.5 : 1.2;
        float amp   = (v_fluid < 1.5) ? 0.055 : 0.035;
        world_pos.y += sin(u_time * speed + world_pos.x * 1.4 + world_pos.z * 1.4) * amp;
    }

    vec3 block_light = v_light.rgb;
    vec3 sky_light = u_sky_light_color * v_light.a * u_skylight_intensity;

    vec3 ambient_floor = vec3(0.05);
    vec3 combined_light = min(block_light + sky_light + ambient_floor, vec3(1.0));
    a_color = vec4(pow(combined_light, vec3(1.0 / u_gamma)), 1.0);

    a_tex_coord = v_tex_coord;
    a_fluid = v_fluid;
    gl_Position = u_projview * world_pos;
}
