#version 450 core

#define FRONT 0u
#define BACK 1u
#define TOP 2u
#define BOTTOM 3u
#define LEFT 4u
#define RIGHT 5u

out vec4 FragColor;
in vec3 vs_in_chunk_pos;
in vec2 texture_coords;
flat in uint face;

in float occlusion;

uniform sampler2D atlas_sampler;
uniform vec2 framebuffer_dim;
uniform uint debug_mode;

uniform float wireframe = 1.0;

vec3 normal(uint face_type) {
    switch(face_type) {
        case FRONT:
            return vec3(0.0,0.0,1.0);
        case TOP:
            return vec3(0.0,1.0,0.0);
        case RIGHT:
            return vec3(0.0,1.0,1.0);
        case BACK:
            return vec3(1.0,1.0,0.0);
        case BOTTOM:
            return vec3(1.0,0.0,1.0);
        case LEFT:
            return vec3(1.0,0.0,0.0);
        default:
            return vec3(0.0);
    }
    return vec3(0.0);
}

bool frag_inside_crosshair(vec2 frag_pos) {
    vec2 crosshair_center = vec2(framebuffer_dim)/2.0;
    float rect_width = 1.0; 
    float rect_height = 10.0;
    return (frag_pos.x >= crosshair_center.x - rect_width && frag_pos.y <= crosshair_center.y + rect_height && frag_pos.x <= crosshair_center.x + rect_width && frag_pos.y >= crosshair_center.y - rect_height) ||
           (frag_pos.x >= crosshair_center.x - rect_height && frag_pos.y <= crosshair_center.y + rect_width && frag_pos.x <= crosshair_center.x + rect_height && frag_pos.y >= crosshair_center.y - rect_width);
}

void main() {
    vec4 color = vec4(0.0);
    if(debug_mode == 0u) {
        color = texture(atlas_sampler,texture_coords) * vec4(1.0 - occlusion);
    }else if(debug_mode == 1u) {
        color = vec4(normal(face),1.0);
    }else if(debug_mode == 2u) {
        color = vec4(1.0 - occlusion);
    }else if(debug_mode == 3u) { 
        color = texture(atlas_sampler,texture_coords);
    }
    if(frag_inside_crosshair(gl_FragCoord.xy))
        color = 1.0 - color;
    FragColor = color*wireframe;
}
