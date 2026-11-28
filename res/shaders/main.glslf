#version 330 core

in vec4 a_color;
in vec2 a_tex_coord;
in float a_fluid;
out vec4 f_color;

uniform sampler2D u_texture0;
uniform float u_time;

vec2 animate_fluid_uv(vec2 uv, float fluid_type) {
    if (abs(fluid_type) < 0.5) {
        return uv;
    }

    const float TILE = 1.0 / 16.0;
    const float PAD  = TILE * 0.15;

    vec2 tile_idx = floor(uv / TILE);
    vec2 tile_min = tile_idx * TILE + vec2(PAD);
    vec2 tile_max = (tile_idx + vec2(1.0)) * TILE - vec2(PAD);
    vec2 inner_uv = mix(tile_min, tile_max, fract(uv / TILE));

    bool is_water = (abs(abs(fluid_type) - 1.0) < 0.25);
    float speed = is_water ? 2.2 : 0.9;
    float amp   = PAD * 0.85;

    vec2 offset = vec2(
        sin(u_time * speed + inner_uv.y * 180.0),
        cos(u_time * speed * 0.8 + inner_uv.x * 180.0)
    ) * amp;

    return clamp(inner_uv + offset, tile_min, tile_max);
}

void main() {
    vec2 uv = animate_fluid_uv(a_tex_coord, a_fluid);
    vec4 tex_color = texture(u_texture0, uv);
    if (tex_color.a < 0.5) {
        discard;
    }

    float alpha = 1.0;
    if (abs(abs(a_fluid) - 1.0) < 0.25) {
        alpha = 0.55;
    }

    f_color = vec4(a_color.rgb * tex_color.rgb, alpha);
}
