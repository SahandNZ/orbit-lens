#version 410 core
layout(location=0) in vec3 position;
layout(location=1) in vec2 texCoord;
layout(location=2) in vec3 partNormal;
layout(location=3) in vec3 partColor;
out vec3 surfaceColor;
uniform mat4 viewProjection;
uniform bool sky;
uniform bool stars;
uniform mat4 skyMatrix;
uniform vec2 resolution;
uniform bool cone;
uniform vec4 footprint;
uniform vec4 emitter;
uniform float segments;
noperspective out vec3 coneCoord;
out vec3 world;
out vec2 uv;
void main() {
    if (stars) {
        vec4 clip = skyMatrix * vec4(position,0);
        gl_Position = vec4(clip.xy,0,clip.w);
        gl_PointSize = clamp(6.8 - texCoord.x * 0.68, 2.5, 9.0) * max(1.0,resolution.y/900.0);
        float brightness = clamp(1.85 * exp(-0.34 * texCoord.x), 0.09, 1.7);
        surfaceColor = brightness * mix(vec3(.65,.80,1),vec3(1,.69,.43),smoothstep(-.3,1.85,texCoord.y));
        return;
    }
    if (cone) {
        if (gl_VertexID == 0) {
            gl_Position = emitter;
            coneCoord = vec3(0);
        } else {
            float theta = 6.28318530718 * float(gl_VertexID-1) / segments;
            vec3 axis = footprint.xyz;
            vec3 east = normalize(cross(vec3(0,0,1), axis));
            vec3 tangent = east*cos(theta) + cross(axis,east)*sin(theta);
            vec3 rim = axis * footprint.w + tangent * sqrt(1.0 - footprint.w*footprint.w);
            vec4 q = viewProjection * vec4(rim, 1);
            gl_Position = q;
            vec2 offset = q.xy - emitter.xy*q.w;
            vec4 dq = viewProjection * vec4(cross(axis,tangent),0);
            vec2 deriv = dq.xy - emitter.xy*dq.w;
            vec2 d = normalize(deriv);
            vec2 v = normalize(offset);
            coneCoord = vec3(v.x*d.y-v.y*d.x, 0, 1);
        }
        return;
    }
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
