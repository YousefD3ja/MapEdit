#Shader Vertex
#version 330 core

layout(location = 0) in vec3 aPos;

uniform vec4 uColor;
uniform mat4 uProjection;
uniform mat4 uView;
uniform mat4 uModel;
uniform float uZoom;

out vec4 color;

void main()
{
    gl_Position = uProjection * uView * vec4(aPos, 1.0f) * uZoom;
    color = uColor;
}


#Shader Fragment
#version 330 core

in vec4 color;
out vec4 FragColor;

void main()
{
    FragColor = color;
}