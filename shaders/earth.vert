#version 410 core
layout(location=0) in vec3 position;
layout(location=1) in vec2 texCoord;
layout(location=2) in vec3 partNormal;
layout(location=3) in vec3 partColor;
out vec3 surfaceColor;
uniform mat4 viewProjection;
uniform bool sky;
out vec3 world;
out vec2 uv;
void main() {
    float light = 0.48 + 0.58 * max(dot(partNormal, normalize(vec3(0.75, -0.42, 0.65))), 0.0);
    surfaceColor = partColor * light;
    if (sky) {
        vec2 corner = vec2((gl_VertexID << 1) & 2, gl_VertexID & 2);
        gl_Position = vec4(2.0 * corner - 1.0, 1.0, 1.0);
    } else {
        world = position;
        uv = texCoord;
        gl_Position = viewProjection * vec4(position, 1.0);
    }
}
