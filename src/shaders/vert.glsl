#version 330 core
out vec2 v_texCoord;

// A simple passthrough vertex shader for a fullscreen quad.
// The quad is composed of two triangles.
// The vertex positions are defined in normalized device coordinates.
float positions[] = float[](
    -1.0, -1.0,
     1.0, -1.0,
    -1.0,  1.0,
     1.0,  1.0
);

void main() {
    vec2 pos = vec2(positions[gl_VertexID * 2], positions[gl_VertexID * 2 + 1]);
    gl_Position = vec4(pos, 0.0, 1.0);
    v_texCoord = pos * 0.5 + 0.5;
}
