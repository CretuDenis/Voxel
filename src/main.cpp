#include <cmath>
#include <cstring>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <iostream>
#include <fstream>
#include <linux/input.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <type_traits>
#define GLM_ENABLE_EXPERIMENTAL
#include <glm/gtx/string_cast.hpp>
#include <glm/gtc/type_ptr.hpp>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "FastNoiseLite.h"

uint32_t debug_mode = 0;
constexpr uint32_t num_debug_modes = 4;
namespace window {
    namespace {
        GLFWwindow *wind;
    }
    
    int32_t width = 0;
    int32_t height = 0;
    int key_state[512]{};

    std::string title{};

    float aspect_ratio = 0.0f;
    double mouse_x = 0.0;
    double mouse_y = 0.0;

    bool fullscreen = false;
    bool paused = false;

    bool frame_buffer_updated = false;
    bool left_clicked = false;
    bool right_clicked = false;

    namespace {
        static void framebuffer_size_callback(GLFWwindow *window, int width, int height) {
            glViewport(0, 0, width, height);
            window::width = width;
            window::height = height;
            if(height == 0)
                return;
            aspect_ratio = static_cast<float>(width) / static_cast<float>(height);
            frame_buffer_updated = true;
        }

        static void mouse_callback(GLFWwindow *window, double xpos, double ypos) {
            mouse_x = xpos;
            mouse_y = ypos;
        }

        static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
            if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
                left_clicked = true;
            }
            if(button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS) {
                right_clicked = true;
            }
        }

        static void key_callback(GLFWwindow *window, int key, int scancode, int action,int mods) {
            key_state[key] = action;

            if (key == GLFW_KEY_F11 && action == GLFW_PRESS) {
                fullscreen = !fullscreen;
                if (fullscreen) {
                    GLFWmonitor *monitor = glfwGetPrimaryMonitor();
                    const GLFWvidmode *mode = glfwGetVideoMode(monitor); 
                    glfwSetWindowMonitor(wind, monitor, 0, 0, mode->width, mode->height,mode->refreshRate);
                    glViewport(0, 0, mode->width, mode->height);
                } else {
                    glfwSetWindowMonitor(wind, nullptr, 0, 0, width, height, 144);
                }
            }

            if(key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) { 
                paused = !paused;  
                if(paused) {
                    glfwSetInputMode(wind,GLFW_CURSOR,GLFW_CURSOR_NORMAL);
                }else {
                    glfwSetInputMode(wind,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
                }
            }

            if(key == GLFW_KEY_Q && action == GLFW_PRESS)
                debug_mode = (debug_mode+1)%num_debug_modes;
            if(key == GLFW_KEY_E && action == GLFW_PRESS) {
                debug_mode--;
                if(debug_mode == -1) {
                    debug_mode = num_debug_modes-1;
                }
            }
        }
    }

    int create(const uint32_t &width, const uint32_t &height,const std::string &title) {
        window::width = width;
        window::height = height;
        window::title = title;
        aspect_ratio = static_cast<float>(width) / height;
        fullscreen = false;

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);

        wind = glfwCreateWindow(width, height, title.c_str(), NULL, NULL);
        if (!wind) return -1;
        glfwMakeContextCurrent(wind);
        glfwSetFramebufferSizeCallback(wind, framebuffer_size_callback);
        glfwSetCursorPosCallback(wind, mouse_callback);
        glfwSetKeyCallback(wind, key_callback);
        glfwSetMouseButtonCallback(wind,mouse_button_callback);

        glfwSetInputMode(wind,GLFW_CURSOR,GLFW_CURSOR_DISABLED);

        return 0;
    }

    void destroy() { glfwDestroyWindow(wind); }
    bool closed() { return glfwWindowShouldClose(wind); }
    void update() { glfwSwapBuffers(wind); glfwPollEvents(); }

    void set_title(const std::string& title) { glfwSetWindowTitle(wind, title.c_str()); }
}

std::string read_txt_file(const std::string& file_path) {
    std::ifstream file_stream(file_path);

    if(!file_stream) return "";
    char ch;
    std::vector<char> char_buff;
    constexpr int32_t initial_size = 1024;
    char_buff.reserve(initial_size);
    while(file_stream.get(ch)) {
        char_buff.push_back(ch);
    }
    
    std::string file_string(char_buff.begin(),char_buff.end());
    file_stream.close();
    return file_string;
}

class shader {
private:
    GLuint program;
    std::unordered_map<std::string,int> uniform_loc_table;
public:
    shader() = delete;
    shader(const std::string& vertex_path,const std::string& fragment_path);
    
    void bind();
    void unbind();
    
    template<typename T> 
    void set_uniform(const T& value,const std::string& name);
};

shader::shader(const std::string& vertex_path,const std::string& fragment_path) {
    std::string vertex_source = read_txt_file(vertex_path);
    std::string fragment_source = read_txt_file(fragment_path);
    
    uint32_t vertex_shader = glCreateShader(GL_VERTEX_SHADER);
    uint32_t fragment_shader = glCreateShader(GL_FRAGMENT_SHADER);

    const GLchar* vert_code = vertex_source.c_str();
    const GLchar* frag_code = fragment_source.c_str();

    glShaderSource(vertex_shader,1,&vert_code,NULL);
    glShaderSource(fragment_shader,1,&frag_code,NULL);
    glCompileShader(vertex_shader);
    glCompileShader(fragment_shader);

    int success;
    char infoLog[512];
    glGetShaderiv(vertex_shader,GL_COMPILE_STATUS,&success);
    
    if(!success) {
        glGetShaderInfoLog(vertex_shader, 512, NULL, infoLog);
        std::cout << "ERROR::SHADER::VERTEX::COMPILATION_FAILED\n";
        std::cout << infoLog << "\n";
        return;
    }

    glGetShaderiv(fragment_shader,GL_COMPILE_STATUS, &success);
    if(!success) {
        glGetShaderInfoLog(fragment_shader,512,NULL,infoLog);
        std::cout << "ERROR::SHADER::FRAGMENT::COMPILATION_FAILED\n";
        std::cout << infoLog << "\n";
        return;
    }

    program = glCreateProgram();

    glAttachShader(program, vertex_shader);
    glAttachShader(program, fragment_shader);

    glLinkProgram(program);

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    glUseProgram(program);
}

void shader::bind() { glUseProgram(program); }
void shader::unbind() { glUseProgram(0); }

template<typename T>
void shader::set_uniform(const T& value,const std::string& name) {
    int uniform_loc = 0;
    auto it = uniform_loc_table.find(name);
    if(it == uniform_loc_table.end()) {
        uniform_loc = glGetUniformLocation(program,name.c_str());
        uniform_loc_table[name] = uniform_loc;
    } else {
        uniform_loc = it->second;
    }

    if constexpr(std::is_same_v<T,float>) {
        glUniform1f(uniform_loc,value);
    }else if constexpr(std::is_same_v<T,glm::vec2>) {
        glUniform2f(uniform_loc,value.x,value.y);
    }else if constexpr(std::is_same_v<T,glm::vec3>) {
        glUniform3f(uniform_loc,value.x,value.y,value.z);
    }else if constexpr(std::is_same_v<T,glm::vec4>) {
        glUniform4f(uniform_loc,value.x,value.y,value.z,value.w);
    }else if constexpr(std::is_same_v<T,glm::mat4>) {
        glUniformMatrix4fv(uniform_loc,1,GL_FALSE,glm::value_ptr(value));
    }else if constexpr(std::is_same_v<T,uint32_t>) {
        glUniform1ui(uniform_loc,value);
    }else if constexpr(std::is_same_v<T,int32_t>) {
        glUniform1i(uniform_loc,value);
    }else if constexpr(std::is_same_v<T,uint64_t> || std::is_same_v<T,GLuint64>) {
        glUniformHandleui64ARB(uniform_loc,value);
    }
}

constexpr glm::vec3 global_up = glm::vec3(0.0f,1.0f,0.0f);

class camera {
private:
    glm::vec3 front;
    glm::vec3 up;
    
    float yaw = -90.0f;
    float pitch = 0.0f;
    float sensitivity = 0.1f;
public:
    glm::vec3 position;
    
    float speed = 50.0f;
public:
    camera() = delete;
    camera(const float& sens);

    void update_mouse_input();
    void update_position(const float& delta_time);

    inline glm::mat4 view() { return glm::lookAt(position,position + front,up); }
};

camera::camera(const float& sens) {
    sensitivity = sens;
    front = glm::vec3(0.0f,0.0f,-1.0f);
    up = global_up;
    position = glm::vec3(0.0f);
}

void camera::update_mouse_input() {
    static float last_x = 0.0f;
    static float last_y = 0.0f;
    static bool first_mouse = true; 

    if(window::paused) {
        first_mouse = true;
        return;
    }

    if (first_mouse)
    {
        last_x = window::mouse_x;
        last_y = window::mouse_y;
        first_mouse = false;
    }

    float xoffset = window::mouse_x - last_x;
    float yoffset = last_y - window::mouse_y;
    last_x = window::mouse_x;
    last_y = window::mouse_y;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f)
        pitch = 89.0f;
    if (pitch < -89.0f)
        pitch = -89.0f;

    glm::vec3 direction;
    direction.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
    direction.y = sin(glm::radians(pitch));
    direction.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
    front = glm::normalize(direction);
}

void camera::update_position(const float& delta_time) {
    float camera_speed = speed * delta_time;
    if(window::key_state[GLFW_KEY_W] == GLFW_REPEAT || window::key_state[GLFW_KEY_W] == GLFW_PRESS)
        position += camera_speed * front;
    if(window::key_state[GLFW_KEY_S] == GLFW_REPEAT || window::key_state[GLFW_KEY_S] == GLFW_PRESS)
        position -= camera_speed * front;
    if(window::key_state[GLFW_KEY_A] == GLFW_REPEAT || window::key_state[GLFW_KEY_A] == GLFW_PRESS)
        position -= glm::normalize(glm::cross(front,up)) * camera_speed;
    if(window::key_state[GLFW_KEY_D] == GLFW_REPEAT || window::key_state[GLFW_KEY_D] == GLFW_PRESS)
        position += glm::normalize(glm::cross(front,up)) * camera_speed;
}

float delta_time = 0.0f;
float last_frame = 0.0f;

//util.hpp
constexpr int32_t bits_needed(int32_t n) {
    return n <= 1 ? 0 : 1 + bits_needed((n + 1) / 2);
}

enum block_type : uint8_t {
    air_block,
    grass_block,
    stone_block,
    num_blocks
};

enum texture_type : uint8_t {
    grass_top,
    stone,
    dirt,
    grass_side,
    wooden_plank,
    stone_slab_block_side,
    stone_slab_block_top,
    brick,
    tnt_side,
    tnt_top,
    tnt_bottom,
    num_textures
};

enum face_type : uint8_t {
    front,back,top,bottom,left,right
};

constexpr uint32_t chunk_dimensions = 32; 
constexpr uint32_t num_faces = 6;

constexpr uint32_t num_bits_position = 3*bits_needed(chunk_dimensions);
constexpr uint32_t num_bits_facetype = bits_needed(num_faces);
constexpr uint32_t num_bits_pos_component = bits_needed(chunk_dimensions);
constexpr uint32_t num_bits_texturetype = bits_needed(texture_type::num_textures);
constexpr uint32_t num_bits_blocktype = bits_needed(block_type::num_blocks);
constexpr uint32_t num_bits_occlusion = 8;

constexpr uint32_t blocks_in_chunk = chunk_dimensions * chunk_dimensions * chunk_dimensions; 
constexpr uint32_t num_bits_face_encoding = num_bits_position + num_bits_texturetype + num_bits_facetype + num_bits_occlusion;

constexpr uint32_t get_face_encoding(const int32_t& block_index,const face_type& face_type,const texture_type& texture_type,const uint8_t& occlusion_state) {
    uint32_t encoding = 0x00000000u; 
    encoding |= block_index;
    encoding |= (uint32_t)face_type << num_bits_position;
    encoding |= (uint32_t)texture_type << (num_bits_position + num_bits_facetype);
    encoding |= (uint32_t)occlusion_state << (num_bits_position + num_bits_facetype + num_bits_texturetype);
    return encoding;
}

#include <bitset>
void print_face_encoding(const uint32_t& face) {
    std::bitset<32> face_bin(face);
    std::cout << face_bin << std::endl;
}

glm::ivec3 convert_1d_3d(const int& i) {
    constexpr int32_t prod = chunk_dimensions * chunk_dimensions;
    glm::ivec3 result = glm::ivec3(0);
    result.z = i / prod;
    int remainder = i%prod;
    result.x = remainder / chunk_dimensions;
    result.y = remainder%chunk_dimensions;

    return result;
}

uint32_t convert_3d_1d(const glm::vec3& pos) {
    return pos.z * (chunk_dimensions * chunk_dimensions) + pos.x * chunk_dimensions + pos.y;
}

constexpr float min_height = 50.0f;
constexpr float max_height = 100.0f;
constexpr float density_threshold = -0.25f;

FastNoiseLite height_noise{};
FastNoiseLite cave_noise{};

constexpr int32_t hashmap_size = 2000;
struct Vec3Hasher {
    size_t operator()(const glm::ivec3& key) const {
        return (size_t)((393241 * key.x) ^ (786433 * key.y) ^ (1572869 * key.z)) % 1000;
    }
};

std::unordered_map<glm::ivec3,std::array<block_type,blocks_in_chunk>,Vec3Hasher> chunk_cache{};

std::array<block_type,blocks_in_chunk> generate_chunk_at(const glm::ivec3& chunk_pos) {
    std::array<block_type,blocks_in_chunk> result;
    result.fill(block_type::air_block);

    glm::ivec3 world_pos = (int32_t)chunk_dimensions * chunk_pos; 

    for(int32_t x = 0; x < chunk_dimensions; x++) {
        for(int32_t z = 0; z < chunk_dimensions; z++) {
            float noise = height_noise.GetNoise((float)(x + world_pos.x),(float)(z + world_pos.z));
            float normalized_noise = (noise + 1.0f)/2.0f;
            int32_t terrain_height = normalized_noise * (max_height - min_height) + min_height;
            
            int32_t terrain_height_chunk_y = terrain_height/chunk_dimensions; 

            if(terrain_height_chunk_y < chunk_pos.y)
                continue;    
            int32_t in_chunk_height = chunk_dimensions-1;
            if(terrain_height_chunk_y == chunk_pos.y)
                in_chunk_height = terrain_height % (chunk_dimensions);

            for (int y = 0; y <= in_chunk_height; y++) {
                int index = convert_3d_1d(glm::ivec3(x, y, z));
                float density = cave_noise.GetNoise((float)(x + world_pos.x),(float)(y + world_pos.y),(float)(z + world_pos.z));
                result[index] = density > density_threshold ? grass_block : air_block;
            }
        }
    }

    return result;
}

void generate_chunk_at(const glm::ivec3& chunk_pos,std::array<block_type,blocks_in_chunk>& chunk_array) {
    chunk_array.fill(block_type::air_block);

    glm::ivec3 world_pos = (int32_t)chunk_dimensions * chunk_pos; 

    for(int32_t x = 0; x < chunk_dimensions; x++) {
        for(int32_t z = 0; z < chunk_dimensions; z++) {
            float noise = height_noise.GetNoise((float)(x + world_pos.x),(float)(z + world_pos.z));
            float normalized_noise = (noise + 1.0f)/2.0f;
            int32_t terrain_height = normalized_noise * (max_height - min_height) + min_height;
            
            int32_t terrain_height_chunk_y = terrain_height/chunk_dimensions; 

            if(terrain_height_chunk_y < chunk_pos.y)
                continue;    
            int32_t in_chunk_height = chunk_dimensions-1;
            if(terrain_height_chunk_y == chunk_pos.y)
                in_chunk_height = terrain_height % (chunk_dimensions);

            for (int y = 0; y <= in_chunk_height; y++) {
                int index = convert_3d_1d(glm::ivec3(x, y, z));
                float density = cave_noise.GetNoise((float)(x + world_pos.x),(float)(y + world_pos.y),(float)(z + world_pos.z));
                chunk_array[index] = density > density_threshold ? grass_block : air_block;
            }
        }
    }
}

std::vector<uint32_t> get_block_faces(const uint32_t& pos_index,const block_type& type,const glm::ivec3& curr_chunk_pos) {
    std::vector<uint32_t> result;
    uint32_t front = -1;
    uint32_t back = -1;
    uint32_t top = -1;
    uint32_t bottom = -1;
    uint32_t left = -1;
    uint32_t right = -1;
    if(type == block_type::grass_block) {
        front  = get_face_encoding(pos_index,face_type::front,grass_side,0);
        back   = get_face_encoding(pos_index,face_type::back,grass_side,0);
        top    = get_face_encoding(pos_index,face_type::top,grass_top,0);
        bottom = get_face_encoding(pos_index,face_type::bottom,dirt,0);
        left   = get_face_encoding(pos_index,face_type::left,grass_side,0);
        right  = get_face_encoding(pos_index,face_type::right,grass_side,0);
    }
    
    return result;
}

#include <unistd.h>

std::vector<uint32_t> compute_chunk_mesh(const std::array<block_type,blocks_in_chunk>& block_array,const glm::ivec3& chunk_pos) {
    std::vector<uint32_t> result;
    int num_faces = blocks_in_chunk;
    result.reserve(3*blocks_in_chunk);

    const glm::ivec3 front_chunk_pos  = chunk_pos + glm::ivec3(0,0,1);
    const glm::ivec3 back_chunk_pos   = chunk_pos + glm::ivec3(0,0,-1);
    const glm::ivec3 top_chunk_pos    = chunk_pos + glm::ivec3(0,1,0);
    const glm::ivec3 bottom_chunk_pos = chunk_pos + glm::ivec3(0,-1,0);
    const glm::ivec3 left_chunk_pos   = chunk_pos + glm::ivec3(1,0,0);
    const glm::ivec3 right_chunk_pos  = chunk_pos + glm::ivec3(-1,0,0);

    std::array<block_type,blocks_in_chunk> front_chunk;  //= generate_chunk_at(chunk_pos + glm::ivec3(0,0,1));
    std::array<block_type,blocks_in_chunk> back_chunk; //  = generate_chunk_at(chunk_pos + glm::ivec3(0,0,-1));
    std::array<block_type,blocks_in_chunk> top_chunk; //    = generate_chunk_at(chunk_pos + glm::ivec3(0,1,0));
    std::array<block_type,blocks_in_chunk> bottom_chunk; //= generate_chunk_at(chunk_pos + glm::ivec3(0,-1,0));
    std::array<block_type,blocks_in_chunk> left_chunk; //  = generate_chunk_at(chunk_pos + glm::ivec3(1,0,0));
    std::array<block_type,blocks_in_chunk> right_chunk; //  = generate_chunk_at(chunk_pos + glm::ivec3(-1,0,0));

    if(chunk_cache.find(front_chunk_pos) != chunk_cache.end()) {
        front_chunk = chunk_cache.at(front_chunk_pos);
    }else {
        generate_chunk_at(front_chunk_pos,front_chunk);
        chunk_cache[front_chunk_pos] = front_chunk;
    }

    if(chunk_cache.find(back_chunk_pos) != chunk_cache.end()) {
        back_chunk = chunk_cache.at(back_chunk_pos);
    }else {
        generate_chunk_at(back_chunk_pos,back_chunk);
        chunk_cache[back_chunk_pos] = back_chunk;
    }

    if(chunk_cache.find(top_chunk_pos) != chunk_cache.end()) {
        top_chunk = chunk_cache.at(top_chunk_pos);
    }else {
        generate_chunk_at(top_chunk_pos,top_chunk);
        chunk_cache[top_chunk_pos] = top_chunk;
    }

    if(chunk_cache.find(bottom_chunk_pos) != chunk_cache.end()) {
        bottom_chunk = chunk_cache.at(bottom_chunk_pos);
    }else {
        generate_chunk_at(bottom_chunk_pos,bottom_chunk);
        chunk_cache[bottom_chunk_pos] = bottom_chunk;
    }

    if(chunk_cache.find(left_chunk_pos) != chunk_cache.end()) {
        left_chunk = chunk_cache.at(left_chunk_pos);
    }else {
        generate_chunk_at(left_chunk_pos,left_chunk);
        chunk_cache[left_chunk_pos] = left_chunk;
    }

    if(chunk_cache.find(right_chunk_pos) != chunk_cache.end()) {
        right_chunk = chunk_cache.at(right_chunk_pos);
    }else {
        generate_chunk_at(right_chunk_pos,right_chunk);
        chunk_cache[right_chunk_pos] = right_chunk;
    }

    for(int i = 0; i < blocks_in_chunk; i++) {
        if(block_array[i] == air_block) {
            continue;
        }
        
        const glm::ivec3 in_chunk_pos = convert_1d_3d(i);
        block_type front_block{air_block},back_block{air_block},top_block{air_block},bottom_block{air_block},left_block{air_block},right_block{air_block};
        
        if(in_chunk_pos.z != chunk_dimensions-1)
            front_block = block_array[convert_3d_1d(glm::ivec3(in_chunk_pos + glm::ivec3(0,0,1)))]; 
        else
            front_block = front_chunk[convert_3d_1d(glm::ivec3(in_chunk_pos.x,in_chunk_pos.y,0))]; 

        if(in_chunk_pos.z != 0)
            back_block = block_array[convert_3d_1d(glm::ivec3(in_chunk_pos + glm::ivec3(0,0,-1)))];
        else
            back_block = back_chunk[convert_3d_1d(glm::ivec3(in_chunk_pos.x,in_chunk_pos.y,chunk_dimensions-1))];

        if(in_chunk_pos.y != chunk_dimensions-1)
            top_block = block_array[convert_3d_1d(in_chunk_pos + glm::ivec3(0,1,0))];
        else
            top_block = top_chunk[convert_3d_1d(glm::ivec3(in_chunk_pos.x,0,in_chunk_pos.z))];

        if(in_chunk_pos.y != 0)
            bottom_block = block_array[convert_3d_1d(in_chunk_pos + glm::ivec3(0,-1,0))]; 
        else
            bottom_block = bottom_chunk[convert_3d_1d(glm::ivec3(in_chunk_pos.x,chunk_dimensions-1,in_chunk_pos.z))];

        if(in_chunk_pos.x != chunk_dimensions-1)
            left_block = block_array[convert_3d_1d(in_chunk_pos + glm::ivec3(1,0,0))];
        else
            left_block = left_chunk[convert_3d_1d(glm::ivec3(0,in_chunk_pos.y,in_chunk_pos.z))];
        
        if(in_chunk_pos.x != 0)
            right_block = block_array[convert_3d_1d(in_chunk_pos + glm::ivec3(-1,0,0))];
        else
            right_block = right_chunk[convert_3d_1d(glm::ivec3(chunk_dimensions-1,in_chunk_pos.y,in_chunk_pos.z))];
        
        if(front_block == air_block)
            result.push_back(get_face_encoding(i,front,grass_side,0));
        if(back_block == air_block)
            result.push_back(get_face_encoding(i,back,grass_side,0));
        if(top_block == air_block)
            result.push_back(get_face_encoding(i,top,grass_top,0));
        if(bottom_block == air_block)
            result.push_back(get_face_encoding(i,bottom,dirt,0));
        if(left_block == air_block)
            result.push_back(get_face_encoding(i,left,grass_side,0));
        if(right_block == air_block)
            result.push_back(get_face_encoding(i,right,grass_side,0));
    }
    return result;
}

bool in_chunk(const glm::ivec3& pos) {
    return pos.x >= 0 && pos.x < chunk_dimensions && pos.y >= 0 && pos.y < chunk_dimensions && pos.z >= 0 && pos.z < chunk_dimensions;
}

block_type get_block_at(const std::array<block_type,blocks_in_chunk>& chunk_blocks,const glm::ivec3& chunk_pos,const glm::ivec3& block_pos) {
    if(in_chunk(block_pos))
        return chunk_blocks[convert_3d_1d(block_pos)]; 
    glm::ivec3 sample_chunk_pos = chunk_pos;
    glm::ivec3 sample_block_pos = glm::ivec3(block_pos);

    if(block_pos.x < 0) {
        sample_chunk_pos.x--;
        sample_block_pos.x = chunk_dimensions-1;
    }
    else if(block_pos.x >= chunk_dimensions) {
        sample_chunk_pos.x++;
        sample_block_pos.x = 0;
    }

    if(block_pos.y < 0) {
        sample_chunk_pos.y--;
        sample_block_pos.y = chunk_dimensions-1;
    }
    else if(block_pos.y >= chunk_dimensions) {
        sample_chunk_pos.y++;
        sample_block_pos.y = 0;
    }

    if(block_pos.z < 0) {
        sample_chunk_pos.z--;
        sample_block_pos.z = chunk_dimensions-1;
    }
    else if(block_pos.z >= chunk_dimensions) {
        sample_chunk_pos.z++;
        sample_block_pos.z = 0;
    }
    
    if(chunk_cache.find(sample_chunk_pos) != chunk_cache.end()) {
        const auto& cached_chunk = chunk_cache[sample_chunk_pos];
        return cached_chunk[convert_3d_1d(sample_block_pos)];
    }

    std::array<block_type,blocks_in_chunk> new_chunk{};
    generate_chunk_at(sample_chunk_pos,new_chunk); 
    chunk_cache[sample_chunk_pos] = new_chunk;
    return new_chunk[convert_3d_1d(sample_block_pos)];
}

struct chunk_mesh {
    std::vector<uint32_t> face_encodings;
    glm::ivec3 position;
    uint32_t vbo_id;
    uint32_t vao_id;

    uint32_t num_faces() const { return face_encodings.size(); }
    const uint32_t* data() const { return face_encodings.data(); }

    chunk_mesh() = delete;
    chunk_mesh(const glm::ivec3& pos) : position(pos) {}

    void draw(shader& default_shader) const { 
        default_shader.set_uniform(glm::translate(glm::mat4(1.0f),(float)chunk_dimensions * glm::vec3(position)),"model");
        glBindVertexArray(vao_id);
        glDrawArraysInstanced(GL_TRIANGLES, 0, 6, face_encodings.size());
    }

    void build(const std::array<block_type,blocks_in_chunk>& block_array) {
        face_encodings = compute_chunk_mesh(block_array,position);
        for(uint32_t& face : face_encodings) {
            const glm::ivec3 pos = convert_1d_3d(face & ~(0xffffffff << num_bits_position));
            const uint32_t type = (face >> num_bits_position) & 0x7; 
            int8_t bottom_left_occlusion = 0;
            int8_t bottom_right_occlusion = 0;
            int8_t top_left_occlusion = 0;
            int8_t top_right_occlusion = 0;

            switch(type) {
                case front: {
                    const glm::ivec3 top_block_pos = pos + glm::ivec3(0,1,1);
                    const glm::ivec3 bottom_block_pos = pos + glm::ivec3(0,-1,1);
                    const glm::ivec3 left_block_pos = pos + glm::ivec3(1,0,1);
                    const glm::ivec3 right_block_pos = pos + glm::ivec3(-1,0,1);

                    block_type top_block = get_block_at(block_array,this->position,top_block_pos);
                    block_type bottom_block = get_block_at(block_array,this->position,bottom_block_pos);
                    block_type left_block = get_block_at(block_array,this->position,left_block_pos);
                    block_type right_block = get_block_at(block_array,this->position,right_block_pos);

                    block_type top_left_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(-1,1,1));
                    block_type top_right_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(1,1,1));
                    block_type bottom_left_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(-1,-1,1));
                    block_type bottom_right_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(1,-1,1));

                    if(top_block != air_block) {
                        ++top_left_occlusion;
                        ++top_right_occlusion;
                    }
                    if(bottom_block != air_block){
                        ++bottom_left_occlusion;
                        ++bottom_right_occlusion;
                    }
                    if(left_block != air_block){
                        ++top_right_occlusion;
                        ++bottom_right_occlusion;
                    }
                    if(right_block != air_block) {
                        ++top_left_occlusion;
                        ++bottom_left_occlusion;
                    }
                    if(top_left_corner_block != air_block) {
                        top_left_occlusion++;
                    }
                    if(top_right_corner_block != air_block) {
                        top_right_occlusion++;
                    }
                    if(bottom_left_corner_block != air_block) {
                        bottom_left_occlusion++;
                    }
                    if(bottom_right_corner_block != air_block) {
                        bottom_right_occlusion++;
                    }
                    break;
                }
                case back: {
                    const glm::ivec3 top_block_pos    = pos + glm::ivec3(0,1,-1);
                    const glm::ivec3 bottom_block_pos = pos + glm::ivec3(0,-1,-1);
                    const glm::ivec3 left_block_pos   = pos + glm::ivec3(1,0,-1);
                    const glm::ivec3 right_block_pos  = pos + glm::ivec3(-1,0,-1);

                    block_type top_block = get_block_at(block_array,this->position,top_block_pos);
                    if(top_block != air_block) {
                        ++top_left_occlusion;
                        ++top_right_occlusion;
                    }

                    block_type bottom_block = get_block_at(block_array,this->position,bottom_block_pos);
                    if(bottom_block != air_block){
                        ++bottom_left_occlusion;
                        ++bottom_right_occlusion;
                    }
                    
                    block_type left_block = get_block_at(block_array,this->position,left_block_pos);
                    if(left_block != air_block) {
                        ++top_left_occlusion;
                        ++bottom_left_occlusion;
                    }

                    block_type right_block = get_block_at(block_array,this->position,right_block_pos);
                    if(right_block != air_block) {
                        ++top_right_occlusion;
                        ++bottom_right_occlusion;
                    }

                    block_type top_left_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(1,1,-1));
                    if(top_left_corner_block != air_block) {
                        top_left_occlusion++;
                    }

                    block_type top_right_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(-1,1,-1));
                    if(top_right_corner_block != air_block) {
                        top_right_occlusion++;
                    }

                    block_type bottom_left_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(1,-1,-1));
                    if(bottom_left_corner_block != air_block) {
                        bottom_left_occlusion++;
                    }

                    block_type bottom_right_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(-1,-1,-1));
                    if(bottom_right_corner_block != air_block) {
                        bottom_right_occlusion++;
                    }

                    break;
                }
                case top: {
                    const glm::ivec3 front_block_pos = pos + glm::ivec3(0,1,1);
                    const glm::ivec3 back_block_pos  = pos + glm::ivec3(0,1,-1);
                    const glm::ivec3 left_block_pos  = pos + glm::ivec3(1,1,0);
                    const glm::ivec3 right_block_pos = pos + glm::ivec3(-1,1,0);

                    const glm::ivec3 top_left_adj_pos     = pos + glm::ivec3(-1,1,-1);
                    const glm::ivec3 top_right_adj_pos    = pos + glm::ivec3(1,1,-1);
                    const glm::ivec3 bottom_left_adj_pos  = pos + glm::ivec3(-1,1,1);
                    const glm::ivec3 bottom_right_adj_pos = pos + glm::ivec3(1,1,1);

                    block_type front_block,back_block,left_block,right_block; 
                    block_type top_left_corner_block,top_right_corner_block,bottom_left_corner_block,bottom_right_corner_block;

                    front_block = get_block_at(block_array,this->position,front_block_pos);
                    if(front_block != air_block) {
                        ++bottom_left_occlusion;
                        ++bottom_right_occlusion;
                    }

                    back_block = get_block_at(block_array,this->position,back_block_pos);
                    if(back_block != air_block) {
                        ++top_left_occlusion;
                        ++top_right_occlusion;
                    }

                    left_block = get_block_at(block_array,this->position,left_block_pos);
                    if(left_block != air_block) {
                        ++top_right_occlusion;
                        ++bottom_right_occlusion;
                    }

                    right_block = get_block_at(block_array,this->position,right_block_pos);
                    if(right_block != air_block) {
                        ++top_left_occlusion;
                        ++bottom_left_occlusion;
                    }

                    top_left_corner_block = get_block_at(block_array,this->position,top_left_adj_pos);
                    top_right_corner_block = get_block_at(block_array,this->position,top_right_adj_pos);
                    bottom_left_corner_block = get_block_at(block_array,this->position,bottom_left_adj_pos);
                    bottom_right_corner_block = get_block_at(block_array,this->position,bottom_right_adj_pos);

                    if(top_left_corner_block != air_block) {
                        ++top_left_occlusion;
                    }
                    if(top_right_corner_block != air_block) {
                        ++top_right_occlusion;
                    }
                    if(bottom_left_corner_block != air_block) {
                        ++bottom_left_occlusion;
                    }
                    if(bottom_right_corner_block != air_block) {
                        ++bottom_right_occlusion;
                    }
                    break;
                }
                case bottom: {
                    const glm::ivec3 front_block_pos = pos + glm::ivec3(0,-1,1);
                    const glm::ivec3 back_block_pos  = pos + glm::ivec3(0,-1,-1);
                    const glm::ivec3 left_block_pos  = pos + glm::ivec3(1,-1,0);
                    const glm::ivec3 right_block_pos = pos + glm::ivec3(-1,-1,0);

                    block_type front_block,back_block,left_block,right_block; 
                    block_type top_left_corner_block,top_right_corner_block,bottom_left_corner_block,bottom_right_corner_block;

                    const glm::ivec3 top_left_adj_pos     = pos + glm::ivec3(-1,-1,1);
                    const glm::ivec3 top_right_adj_pos    = pos + glm::ivec3(1,-1,1);
                    const glm::ivec3 bottom_left_adj_pos  = pos + glm::ivec3(-1,-1,-1);
                    const glm::ivec3 bottom_right_adj_pos = pos + glm::ivec3(1,-1,-1);

                    front_block = get_block_at(block_array,this->position,front_block_pos);
                    if(front_block != air_block) {
                        ++top_left_occlusion;
                        ++top_right_occlusion;
                    }
                    
                    back_block = get_block_at(block_array,this->position,back_block_pos);
                    if(back_block != air_block) {
                        ++bottom_left_occlusion;
                        ++bottom_right_occlusion;
                    }
                    
                    left_block = get_block_at(block_array,this->position,left_block_pos);
                    if(left_block != air_block) {
                        ++top_right_occlusion;
                        ++bottom_right_occlusion;
                    }

                    right_block = get_block_at(block_array,this->position,right_block_pos);
                    if(right_block != air_block) {
                        ++top_left_occlusion;
                        ++bottom_left_occlusion;
                    }

                    top_left_corner_block     = get_block_at(block_array,this->position,top_left_adj_pos);
                    top_right_corner_block    = get_block_at(block_array,this->position,top_right_adj_pos);
                    bottom_left_corner_block  = get_block_at(block_array,this->position,bottom_left_adj_pos);
                    bottom_right_corner_block = get_block_at(block_array,this->position,bottom_right_adj_pos);

                    if(top_left_corner_block != air_block) {
                        ++top_left_occlusion;
                    }
                    if(top_right_corner_block != air_block) {
                        ++top_right_occlusion;
                    }
                    if(bottom_left_corner_block != air_block) {
                        ++bottom_left_occlusion;
                    }
                    if(bottom_right_corner_block != air_block) {
                        ++bottom_right_occlusion;
                    }

                    break;
                }
                case left: {
                    const glm::ivec3 front_block_pos = pos + glm::ivec3(1,0,1);
                    const glm::ivec3 back_block_pos = pos + glm::ivec3(1,0,-1);
                    const glm::ivec3 top_block_pos = pos + glm::ivec3(1,1,0);
                    const glm::ivec3 bottom_block_pos = pos + glm::ivec3(1,-1,0);

                    block_type front_block = get_block_at(block_array,this->position,front_block_pos);
                    block_type back_block = get_block_at(block_array,this->position,back_block_pos);
                    block_type top_block = get_block_at(block_array,this->position,top_block_pos);
                    block_type bottom_block = get_block_at(block_array,this->position,bottom_block_pos);

                    block_type top_left_corner_block     = get_block_at(block_array,this->position,pos + glm::ivec3(1,1,1));
                    block_type top_right_corner_block    = get_block_at(block_array,this->position,pos + glm::ivec3(1,1,-1));
                    block_type bottom_left_corner_block  = get_block_at(block_array,this->position,pos + glm::ivec3(1,-1,1));
                    block_type bottom_right_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(1,-1,-1));

                    if(front_block != air_block) {
                        ++top_left_occlusion;
                        ++bottom_left_occlusion;
                    }
                    if(back_block != air_block) {
                        ++top_right_occlusion;
                        ++bottom_right_occlusion;
                    }
                    if(top_block != air_block) {
                        ++top_left_occlusion;
                        ++top_right_occlusion;
                    }
                    if(bottom_block != air_block) {
                        ++bottom_left_occlusion;
                        ++bottom_right_occlusion;
                    }

                    if(top_left_corner_block != air_block) {
                        top_left_occlusion++;
                    }
                    if(top_right_corner_block != air_block) {
                        top_right_occlusion++;
                    }
                    if(bottom_left_corner_block != air_block) {
                        bottom_left_occlusion++;
                    }
                    if(bottom_right_corner_block != air_block) {
                        bottom_right_occlusion++;
                    }

                    break;
                }
                case right: {
                    const glm::ivec3 front_block_pos = pos + glm::ivec3(-1,0,1);
                    const glm::ivec3 back_block_pos = pos + glm::ivec3(-1,0,-1);
                    const glm::ivec3 top_block_pos = pos + glm::ivec3(-1,1,0);
                    const glm::ivec3 bottom_block_pos = pos + glm::ivec3(-1,-1,0);

                    block_type front_block = get_block_at(block_array,this->position,front_block_pos);
                    block_type back_block = get_block_at(block_array,this->position,back_block_pos);
                    block_type top_block = get_block_at(block_array,this->position,top_block_pos);
                    block_type bottom_block = get_block_at(block_array,this->position,bottom_block_pos);

                    block_type top_left_corner_block     = get_block_at(block_array,this->position,pos + glm::ivec3(-1,1,-1));
                    block_type top_right_corner_block    = get_block_at(block_array,this->position,pos + glm::ivec3(-1,1,1));
                    block_type bottom_left_corner_block  = get_block_at(block_array,this->position,pos + glm::ivec3(-1,-1,-1));
                    block_type bottom_right_corner_block = get_block_at(block_array,this->position,pos + glm::ivec3(-1,-1,1));

                    if(front_block != air_block) {
                        ++top_right_occlusion;
                        ++bottom_right_occlusion;
                    }
                    if(back_block != air_block) {
                        ++top_left_occlusion;
                        ++bottom_left_occlusion;
                    }
                    if(top_block != air_block) {
                        ++top_left_occlusion;
                        ++top_right_occlusion;
                    }
                    if(bottom_block != air_block) {
                        ++bottom_left_occlusion;
                        ++bottom_right_occlusion;
                    }

                    if(top_left_corner_block != air_block) {
                        top_left_occlusion++;
                    }
                    if(top_right_corner_block != air_block) {
                        top_right_occlusion++;
                    }
                    if(bottom_left_corner_block != air_block) {
                        bottom_left_occlusion++;
                    }
                    if(bottom_right_corner_block != air_block) {
                        bottom_right_occlusion++;
                    }

                    break;
                }
                default: 
                    break;
            }

            constexpr uint32_t current_total_bits = num_bits_position + num_bits_facetype + num_bits_texturetype; 

            face |= (uint32_t)bottom_left_occlusion << current_total_bits;
            face |= (uint32_t)bottom_right_occlusion << (current_total_bits + 2);
            face |= (uint32_t)top_left_occlusion << (current_total_bits + 4);
            face |= (uint32_t)top_right_occlusion << (current_total_bits + 6);
        }

        glGenVertexArrays(1,&vao_id);
        glBindVertexArray(vao_id);

        glGenBuffers(1,&vbo_id);
        glBindBuffer(GL_ARRAY_BUFFER,vbo_id);
        glBufferData(GL_ARRAY_BUFFER,face_encodings.size() * sizeof(uint32_t),face_encodings.data(),GL_STATIC_DRAW);
        glVertexAttribIPointer(0,1,GL_UNSIGNED_INT,sizeof(uint32_t),(void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribDivisor(0, 1);
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER,0);
    }

    void destroy() {
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER,0);
        
        glDeleteBuffers(1,&vbo_id);
        glDeleteVertexArrays(1,&vao_id);
    }
};

struct hit_info {
    glm::ivec3 chunk_pos;
    glm::ivec3 voxel_pos;
    glm::ivec3 normal;
    uint32_t in_chunk_index;
    block_type block;
};

hit_info ray_march(const glm::vec3& ray_origin,const glm::vec3& dir,const uint32_t& max_range) {
    constexpr int32_t chunk_size = chunk_dimensions;
    constexpr float epsilon = 0.0001; 
    constexpr float voxel_size = 1.0;

    glm::vec3 origin = ray_origin;
    glm::ivec3 ray_step = glm::sign(dir);
    glm::vec3 t_max = glm::vec3(0.0);
    glm::vec3 t_delta = glm::vec3(1.0);

    glm::ivec3 hit_normal = glm::ivec3(0);

    const glm::ivec3 horizontal_normal = glm::ivec3(-ray_step.x,0,0);
    const glm::ivec3 vertical_normal = glm::ivec3(0,-ray_step.y,0);
    const glm::ivec3 depth_normal = glm::ivec3(0,0,-ray_step.z);

    if(glm::abs(dir.x) < epsilon) {
        t_max.x = FLT_MAX;
        t_delta.x = FLT_MAX;
    }else {
        t_delta.x = 1.0f/glm::abs(dir.x);
        if(dir.x > 0.0f)
            t_max.x = (glm::floor(origin.x) + 1 - origin.x ) / dir.x;
        else 
            t_max.x = (glm::floor(origin.x) - origin.x) / dir.x; 
    }
    
    if(glm::abs(dir.y) < epsilon) {
        t_max.y = FLT_MAX;
        t_delta.y = FLT_MAX;
    }else {
        t_delta.y = 1.0f/abs(dir.y);
        if(dir.y > 0.0f)
            t_max.y = (glm::floor(origin.y) + 1 - origin.y) / dir.y;
        else 
            t_max.y = (glm::floor(origin.y) - origin.y) / dir.y; 
    }

     if(glm::abs(dir.z) < epsilon) {
        t_max.z = FLT_MAX;
        t_delta.z = FLT_MAX; 
     }else {
        t_delta.z = 1.0f/abs(dir.z);
        if(dir.z > 0.0f)
            t_max.z =  (glm::floor(origin.z) + 1 - origin.z) / dir.z;
        else 
            t_max.z = (glm::floor(origin.z) - origin.z) / dir.z; 
    }
  
    int32_t steps = 0;
    float t = 0;
    glm::ivec3 current_voxel = glm::ivec3(0);
    hit_info info;
    std::system("clear");

    while(t < max_range) {
        glm::vec3 world_pos = ray_origin + t*dir;
        current_voxel = glm::floor(world_pos);
        const glm::ivec3 current_chunk = glm::floor(world_pos/(float)chunk_dimensions);
        const auto& blocks = chunk_cache[current_chunk];
        const glm::ivec3 local_pos = glm::floor(glm::mod(world_pos,(float)chunk_dimensions));
        const uint32_t index = convert_3d_1d(local_pos);
        if(blocks[index] != air_block) {
            return {current_chunk,current_voxel,hit_normal,index,blocks[index]};
        }
        t += 0.1f;
    }
    
    return {glm::ivec3(INT_MAX),glm::ivec3(INT_MAX),glm::ivec3(0),UINT_MAX,air_block};
}

int main() { 
    static_assert(num_bits_face_encoding <= 32,"ENCODING SIZE SURPASSED! CHECK FACE ENCODING!");

    if (!glfwInit()) {
        std::cout << "failed to initialize GLFW" << std::endl; 
        return 0;
    }

    window::create(1280, 960, "TestCraft");

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cout << "couldn't load glad" << std::endl;
        return -1;
    }
    
    glViewport(0, 0, window::width, window::height);
    glFrontFace(GL_CW);
    glEnable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);

    shader default_shader("../shaders/vertex_shader.glsl","../shaders/fragment_shader.glsl");
    camera default_camera(0.1f);

    height_noise.SetNoiseType(FastNoiseLite::NoiseType_OpenSimplex2);
    height_noise.SetSeed(0);

    cave_noise.SetNoiseType(FastNoiseLite::NoiseType_Perlin);
    cave_noise.SetSeed(0);

    glm::mat4 model = glm::mat4(1.0f);
    glm::mat4 projection = glm::mat4(1.0f);
    projection = glm::perspective(glm::radians(90.0f),window::aspect_ratio,0.01f,1000.0f);

    default_shader.set_uniform(model,"model");
    default_shader.set_uniform(projection,"proj");

    default_shader.set_uniform(chunk_dimensions,"chunk_dim");
    default_shader.set_uniform(num_bits_position,"num_bits_position");
    default_shader.set_uniform(num_bits_texturetype,"num_bits_texturetype");

    // texture work
    uint32_t texture_atlas;
    glGenTextures(1, &texture_atlas);
    glBindTexture(GL_TEXTURE_2D, texture_atlas); 
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);	
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    int32_t width, height, channels;
    stbi_set_flip_vertically_on_load(true); 
    uint8_t *data = stbi_load("../assets/custom_atlas.png", &width, &height, &channels, 0);
    if (!data) {
        std::cout << "couldn't load texture atlas\n";
        return -1;
    }

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);
    stbi_image_free(data);

    default_shader.set_uniform(0,"atlas_sampler");

    glm::ivec3 camera_chunk = (glm::ivec3)default_camera.position/glm::ivec3(chunk_dimensions);
    std::unordered_map<uint64_t,chunk_mesh> meshes;
    default_camera.speed = 20.0f;

    std::vector<chunk_mesh> mesh_vector{};
    for(int x = -3; x <= 3; x++) {
        for(int y = -3; y <= 3; y++) {
            for(int z = -3; z <= 3; z++) {
                chunk_mesh mesh(glm::ivec3(x,y,z));
                std::array<block_type,blocks_in_chunk> blocks{};
                generate_chunk_at(glm::ivec3(x,y,z),blocks);
                mesh.build(blocks);
                mesh_vector.push_back(mesh);
            }
        }
    }

    std::vector<uint32_t> block = {
        get_face_encoding(0,front,dirt,0),
        get_face_encoding(0,back,dirt,0),
        get_face_encoding(0,top,dirt,0),
        get_face_encoding(0,bottom,dirt,0),
        get_face_encoding(0,left,dirt,0),
        get_face_encoding(0,right,dirt,0),
    };

    GLuint wireframe_vao;
    GLuint wireframe_vbo;

    glGenVertexArrays(1,&wireframe_vao);
    glBindVertexArray(wireframe_vao);

    glGenBuffers(1,&wireframe_vbo);
    glBindBuffer(GL_ARRAY_BUFFER,wireframe_vbo);
    glBufferData(GL_ARRAY_BUFFER,block.size() * sizeof(uint32_t),block.data(),GL_STATIC_DRAW);
    glVertexAttribIPointer(0,1,GL_UNSIGNED_INT,sizeof(uint32_t),(void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribDivisor(0, 1);
    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER,0);

    default_shader.set_uniform(glm::vec2(window::width,window::height),"framebuffer_dim");

    uint32_t max_range = 10;
    const glm::vec4 target = glm::inverse(projection) * glm::vec4(0.0,0.0,-1.0,1.0);

    while (!window::closed()) {
        float current_frame = glfwGetTime();
        delta_time = current_frame - last_frame;
        last_frame = current_frame;

        glClearColor(0.52, 0.68, 1.0, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        default_shader.set_uniform(debug_mode,"debug_mode");

        default_camera.update_mouse_input();
        default_camera.update_position(delta_time);
        
        if(window::left_clicked) {
            // breaking blocks
            const glm::vec3 dir = glm::vec3( glm::inverse(default_camera.view()) * glm::vec4(glm::normalize(glm::vec3(target.x,target.y,target.z)/target.w),0.0f));
            const hit_info info = ray_march(default_camera.position, dir,max_range);
            if(info.block != air_block) {
                auto& clicked_chunk_blocks = chunk_cache[info.chunk_pos]; 
                const uint32_t block_pos = info.in_chunk_index;
                clicked_chunk_blocks[block_pos] = air_block;

                chunk_mesh new_mesh(info.chunk_pos);
                new_mesh.build(clicked_chunk_blocks); 
                for(auto& chunk_mesh : mesh_vector) {
                    if(chunk_mesh.position != info.chunk_pos)
                        continue;
                    chunk_mesh.destroy();
                    chunk_mesh = new_mesh;
                    break;
                }
            }
            window::left_clicked = false;
            // breaking blocks
        }
        if(window::right_clicked) {
            // placing blocks
            window::right_clicked = false;
            // placing blocks
        }

        const glm::vec4 target = glm::inverse(projection) * glm::vec4(0.0,0.0,-1.0,1.0);
        const glm::vec3 dir = glm::vec3( glm::inverse(default_camera.view()) * glm::vec4(glm::normalize(glm::vec3(target.x,target.y,target.z)/target.w),0.0f));
        glm::ivec3 normal = glm::ivec3(0);
        hit_info info = ray_march(default_camera.position, dir,max_range);
        glm::ivec3 current_camera_chunk = glm::floor(default_camera.position/glm::vec3(chunk_dimensions)); 

        default_shader.bind();
        default_shader.set_uniform(default_camera.view(),"view");

        if(window::frame_buffer_updated) {
            projection = glm::perspective(glm::radians(90.0f),window::aspect_ratio,0.01f,1000.0f);
            default_shader.set_uniform(projection,"proj");
            default_shader.set_uniform(glm::vec2(window::width,window::height),"framebuffer_dim");
            window::frame_buffer_updated = false;
        }

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D,texture_atlas);
         
        default_shader.set_uniform(1.0f,"wireframe");
        for(const auto& mesh : mesh_vector) {
            mesh.draw(default_shader);
        }

        glBindVertexArray(wireframe_vao);
        glLineWidth(4.0f);
        default_shader.set_uniform(glm::translate(model,(glm::vec3)info.voxel_pos),"model");
        default_shader.set_uniform(0.0f,"wireframe");
        glDrawArraysInstanced(GL_LINES, 0, 6, block.size());

        std::string debug_title = glm::to_string(current_camera_chunk) + " " + glm::to_string(glm::ivec3(default_camera.position));
        window::set_title(debug_title);

        window::update();
    }
    
    window::destroy(); 
    glfwTerminate();
}
