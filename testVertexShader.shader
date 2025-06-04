#version 330 core
layout (location = 0) in uint faceData;

out vec2 TexCoord;
out vec3 color;
flat out uint face_orientation;

uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;

uniform vec3 chunkOffset;
uniform float numTextures;
uniform float u_time;

//TOP 0
//BOTTOM 1
//LEFT 2
//RIGHT 3
//FRONT 4
//BACK 5

const float PI = 3.14159;

float sin2f(float x,float y)
{
    return sin(x + u_time/2.0f)*cos(PI*y) + sin(y)*cos(x);
}

float cos2f(float x,float y)
{
    return cos(PI*x + u_time/2.0f)*cos(y) - sin(y)*sin(PI*x);
}

vec3 getFaceVertex(int vertexID, int faceType)
{
    vec3 bottomLeft, bottomRight, topLeft, topRight;

    if (faceType == 4) // top face
    {
        bottomLeft  = vec3(0.0, 1.0, 1.0);
        bottomRight = vec3(1.0, 1.0, 1.0);
        topLeft     = vec3(0.0, 1.0, 0.0);
        topRight    = vec3(1.0, 1.0, 0.0);
    }
    else if (faceType == 5)
    {
        bottomLeft  = vec3(0.0, 0.0, 0.0);
        bottomRight = vec3(1.0, 0.0, 0.0);
        topLeft     = vec3(0.0, 0.0, 1.0);
        topRight    = vec3(1.0, 0.0, 1.0);
    }
    else if (faceType == 0)
    {
        bottomLeft  = vec3(0.0, 0.0, 0.0);
        bottomRight = vec3(0.0, 0.0, 1.0);
        topLeft     = vec3(0.0, 1.0, 0.0);
        topRight    = vec3(0.0, 1.0, 1.0);
    }
    else if (faceType == 1)
    {
        bottomLeft  = vec3(1.0, 0.0, 1.0);
        bottomRight = vec3(1.0, 0.0, 0.0);
        topLeft     = vec3(1.0, 1.0, 1.0);
        topRight    = vec3(1.0, 1.0, 0.0);
    }
    else if (faceType == 2) 
    {
        bottomLeft  = vec3(0.0, 0.0, 1.0);
        bottomRight = vec3(1.0, 0.0, 1.0);
        topLeft     = vec3(0.0, 1.0, 1.0);
        topRight    = vec3(1.0, 1.0, 1.0);
    }
    else if (faceType == 3)
    {
        bottomLeft  = vec3(1.0, 0.0, 0.0);
        bottomRight = vec3(0.0, 0.0, 0.0);
        topLeft     = vec3(1.0, 1.0, 0.0);
        topRight    = vec3(0.0, 1.0, 0.0);
    }

    vec3 faceCorners[6] = vec3[6](
        bottomLeft, topLeft, bottomRight,
        bottomRight, topLeft, topRight
    );

    return faceCorners[vertexID];
}

vec2 sampleTextureCoords(int vertexID)
{
    uint textureIndex = (faceData >> 20) & 0x000000FFu;
    vec2 point = vec2(0.0);
    int intNumTextures = int(numTextures);
    if(vertexID == 0)
    {
        point = vec2(0.0,1.0/numTextures); // bottom left
        point.x = (int(textureIndex)%intNumTextures)/numTextures;
        point.y = (int(textureIndex)/intNumTextures+1)/numTextures;
        return point;
    }
    if(vertexID == 2 || vertexID == 3)
    {
        point =  vec2(1.0/numTextures,1.0/numTextures);
        point.x = (int(textureIndex)%intNumTextures+1)/numTextures; // bottom right
        point.y = (int(textureIndex)/intNumTextures+1)/numTextures;
        return point;

    }
    if(vertexID == 1 || vertexID == 4)
    {
        point = vec2(0.0,0.0);
        point.x = (int(textureIndex)%intNumTextures)/numTextures;
        point.y = (int(textureIndex)/intNumTextures)/numTextures; // top left
        return point;
    }
    point = vec2(1.0/numTextures,0.0);
    point.x = (int(textureIndex)%intNumTextures+1)/numTextures;
    point.y = (int(textureIndex)/intNumTextures)/numTextures;

    return point;
}

vec3 getInChunkPos()
{
    vec3 chunkPos = vec3(0.0);
    chunkPos.x = faceData & 0x0000000Fu;
    chunkPos.y = (faceData >> 4) & 0x000001FFu;
    chunkPos.z = (faceData >> 13) & 0x0000000Fu;
    return chunkPos;
}

void main()
{
    uint faceType = (faceData >> 17) & 0x00000007u;
    uint textureIndex = (faceData >> 20) & 0x000000FFu;
    face_orientation = faceType;

    vec3 vertexPos = getFaceVertex(gl_VertexID,int(faceType));
    vec3 chunkPos = getInChunkPos();

    vec3 worldPos = vertexPos + chunkPos + chunkOffset;

    if(textureIndex == 222u)
        worldPos = worldPos + vec3(0.0,(sin2f(worldPos.x,worldPos.z) + cos2f(worldPos.x,worldPos.z))/10 - 0.2,0.0);

    vec4 pos = proj*view*model*vec4(worldPos, 1.0);
    gl_Position = pos;
    TexCoord = sampleTextureCoords(gl_VertexID);

    color = vec3(vertexPos);
}