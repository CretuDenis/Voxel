#version 450 core

layout (location = 0) in uint face_data; 

#define FRONT 0
#define BACK 1
#define TOP 2
#define BOTTOM 3
#define LEFT 4
#define RIGHT 5

#define num_bits_facetype 3
#define num_bits_occlusion 8

uniform mat4 model;
uniform mat4 proj;
uniform mat4 view;

uniform uint num_bits_position;
uniform uint num_bits_texturetype;
uniform uint chunk_dim;

out vec3 vs_in_chunk_pos;
out vec2 texture_coords;
out float occlusion;

flat out uint face;

uvec3 convert_1d_3d(uint i) {
    uvec3 result = uvec3(0);
    result.z = i / (chunk_dim * chunk_dim);
    uint remainder = i%(chunk_dim * chunk_dim);
    result.x = remainder / chunk_dim;
    result.y = remainder%chunk_dim;

    return result;
}

uint convert_3d_1d(uvec3 pos) {
    return pos.z * (chunk_dim * chunk_dim) + pos.x * chunk_dim + pos.y;
}

vec2 compute_texture_coord(int vertex_id,uint texture_type) {
    
    vec2 in_atlas_pos = vec2(mod(texture_type,16),15 - texture_type/16);

    if(vertex_id == 0 || vertex_id == 4) // bottom left
        return in_atlas_pos / 16.0;
    if(vertex_id == 3) // bottom right
        return (vec2(1.0,0.0) + in_atlas_pos) / 16.0;
    if(vertex_id == 1) //top left 
        return (vec2(0.0,1.0) + in_atlas_pos) / 16.0;

    //top right
    return (vec2(1.0) + in_atlas_pos) / 16.0;
}

float compute_occlusion(int vertex_id,uint occlusion_encoding) {
    if(vertex_id == 0 || vertex_id == 4) {
        float bottom_left_occlusion = float((occlusion_encoding & 0x3u))/4.0;
        return bottom_left_occlusion;
    }

    if(vertex_id == 3) {
        float bottom_right_occlusion = float((occlusion_encoding >> 2) & 0x3u)/4.0f;
        return bottom_right_occlusion;
    }

    if(vertex_id == 1) {
        float top_left_occlusion = float((occlusion_encoding >> 4) & 0x3u)/4.0;
        return top_left_occlusion;
    }

    float top_right_occlusion = float((occlusion_encoding >> 6) & 0x3u)/4.0;
    return top_right_occlusion;
}

vec3 get_current_vertex_coordinates(int vertex_id,uint face_type)
{
    vec3 bottom_left, bottom_right, top_left, top_right;
    if(face_type == FRONT) {
        bottom_left  = vec3(0.0, 0.0, 1.0);
        bottom_right = vec3(1.0, 0.0, 1.0);
        top_left     = vec3(0.0, 1.0, 1.0);
        top_right    = vec3(1.0, 1.0, 1.0);
    }else if(face_type == BACK) {
        bottom_left  = vec3(1.0, 0.0, 0.0);
        bottom_right = vec3(0.0, 0.0, 0.0);
        top_left     = vec3(1.0, 1.0, 0.0);
        top_right    = vec3(0.0, 1.0, 0.0);
    }else if(face_type == TOP){
        bottom_left  = vec3(0.0, 1.0, 1.0);
        bottom_right = vec3(1.0, 1.0, 1.0);
        top_left     = vec3(0.0, 1.0, 0.0);
        top_right    = vec3(1.0, 1.0, 0.0);
    }else if(face_type == BOTTOM) {
        bottom_left  = vec3(0.0, 0.0, 0.0);
        bottom_right = vec3(1.0, 0.0, 0.0);
        top_left     = vec3(0.0, 0.0, 1.0);
        top_right    = vec3(1.0, 0.0, 1.0);
    }else if(face_type == LEFT) {
        bottom_left  = vec3(1.0, 0.0, 1.0);
        bottom_right = vec3(1.0, 0.0, 0.0);
        top_left     = vec3(1.0, 1.0, 1.0);
        top_right    = vec3(1.0, 1.0, 0.0);
    }else if(face_type == RIGHT) {
        bottom_left  = vec3(0.0, 0.0, 0.0);
        bottom_right = vec3(0.0, 0.0, 1.0);
        top_left     = vec3(0.0, 1.0, 0.0);
        top_right    = vec3(0.0, 1.0, 1.0);

    }

    vec3 face_corners[6] = vec3[6](
        bottom_left, top_left, top_right,
        bottom_right, bottom_left, top_right
    );

    return face_corners[vertex_id];
}

void main() {
    uint pos_index = face_data & ~(0xffffffffu << num_bits_position);
    vec3 pos_3d = vec3(convert_1d_3d(pos_index)); 
    uint face_type = (face_data >> num_bits_position) & 0x00000007u;
    uint texture_type = (face_data >> (num_bits_position + num_bits_facetype)) & ~(0xffffffffu << num_bits_texturetype);
    uint occlusion_state = (face_data >> (num_bits_position + num_bits_facetype + num_bits_texturetype)) & ~(0xffffffffu << num_bits_occlusion);

    vec3 vertex_coord = get_current_vertex_coordinates(gl_VertexID,face_type);
    vec3 in_chunk_pos = vertex_coord + pos_3d;

    face = face_type;
    vs_in_chunk_pos = pos_3d;
    texture_coords = compute_texture_coord(gl_VertexID,texture_type);
    occlusion = compute_occlusion(gl_VertexID,occlusion_state);

    gl_Position = proj * view * model * vec4(in_chunk_pos,1.0); 
}
