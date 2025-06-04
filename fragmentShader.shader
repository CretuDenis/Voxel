#version 330 core
out vec4 FragColor;
in vec2 TexCoord;
in vec3 color;
flat in uint face_orientation;
uniform sampler2D ourTexture;
uniform sampler2D handTexture;
uniform vec3 testColor;

float near = 0.0001; 
float far  = 1000.0; 
  
float LinearizeDepth(float depth) 
{
    float z = depth * 2.0 - 1.0;
    return (2.0 * near * far) / (far + near - z * (far - near));	
}

void main()
{
    vec4 base_color = texture(ourTexture,TexCoord);
    vec4 multiplier = vec4(1.0);
    
    if(face_orientation == 0u)
        multiplier = vec4(0.7,0.8,0.8,1.0);
    else if(face_orientation == 1u)
        multiplier = vec4(0.75,0.85,0.85,1.0);
    else if(face_orientation == 2u)
        multiplier = vec4(0.75,0.85,0.85,1.0);
    else if(face_orientation == 3u)
        multiplier = vec4(0.7,0.8,0.8,1.0);
    else if(face_orientation == 4u)
        multiplier = vec4(0.95,0.95,0.95,1.0);
    else
        multiplier = vec4(0.5,0.5,0.5,1.0);
    
    float depth = LinearizeDepth(gl_FragCoord.z);
    FragColor = base_color * multiplier * vec4(1.0,1.0,0.8,1.0);
    if(FragColor.a < 0.1)
        discard;
} 