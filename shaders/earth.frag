#version 410 core
in vec3 world;
in vec2 uv;
out vec4 color;
uniform sampler2D surfaceMap;
uniform vec3 eye;
uniform vec2 resolution;
uniform mat4 inverseVP;
uniform bool sky;
uniform bool spacecraft;
in vec3 surfaceColor;
uniform bool atmosphere;
uniform vec3 sun;
uniform vec4 footprint;
uniform vec4 beamEnds;
uniform float beamRadius;
const vec3 air = vec3(0.12, 0.45, 1.0);

float hash(vec2 p) {
    vec3 q = fract(p.xyx * vec3(0.1031, 0.1030, 0.0973));
    q += dot(q, q.yzx + 33.33);
    return fract((q.x + q.y) * q.z);
}

// Draw before the spacecraft pass so the bus and solar panels occlude the light.
vec3 sensorLight() {
    if (beamRadius <= 0.0) return vec3(0.0);
    vec2 delta = beamEnds.zw - beamEnds.xy;
    vec2 relative = gl_FragCoord.xy - beamEnds.xy;
    float t = clamp(dot(relative, delta) / max(dot(delta, delta), 1.0), 0.0, 1.0);
    float scale = resolution.y / 760.0;
    float d = length(relative - t * delta) / scale;
    float hit = length(gl_FragCoord.xy - beamEnds.zw) / scale;
    float spread = beamRadius * t / scale;
    vec3 gold = vec3(1.0, 0.37, 0.045);
    vec3 core = vec3(1.0, 0.93, 0.60);
    float cone = 1.0 - smoothstep(0.0, max(spread, 1.0), d);
    return core * (exp(-0.70 * d*d) + exp(-0.045 * hit*hit))
         + gold * (0.85 * exp(-0.19 * d) + 0.75 * exp(-0.075 * hit) + 0.26 * cone);
}

void main() {
    if (spacecraft) {
        color = vec4(surfaceColor, 1.0);
        return;
    }
    if (sky) {
        vec2 ndc = gl_FragCoord.xy / resolution * 2.0 - 1.0;
        vec4 point = inverseVP * vec4(ndc, 0, 1);
        vec3 ray = normalize(point.xyz / point.w - eye);
        vec3 tangent = eye - ray * dot(eye, ray);
        float height = max(length(tangent) - 1.0, 0.0);
        float day = smoothstep(-0.14, 0.5, dot(tangent, sun));
        vec2 grid = gl_FragCoord.xy / 36.0;
        vec2 cell = floor(grid);
        vec2 delta = fract(grid) - (0.1 + 0.8 * vec2(hash(cell), hash(cell + 13.0)));
        float stars = pow(hash(cell + 7.0), 4.0) * exp(-dot(delta, delta) * 1700.0);
        vec3 space = vec3(0.008, 0.014, 0.03) + vec3(0.66, 0.74, 0.82) * stars;
        if (atmosphere && dot(eye, ray) < 0.0) space += air * day * 0.75 * exp(-height * 82.0);
        color = vec4(space + sensorLight(), 1);
        return;
    }
    vec3 n = normalize(world);
    float mu = dot(n, sun);
    float daylight = smoothstep(-0.09, 0.13, mu);
    vec3 albedo = texture(surfaceMap, uv).rgb;
    vec3 lit = albedo * (0.009 + daylight * (0.15 + 0.95 * max(mu, 0.0)));
    float rim = 1.0 - max(dot(n, normalize(eye - world)), 0.0);
    if (atmosphere) lit += pow(air, vec3(2.2)) * pow(rim, 4.0) * daylight * 0.7;
    vec3 rgb = pow(lit, vec3(1.0 / 2.2));
    if (footprint.w <= 1.0) {
        float edge = dot(n, footprint.xyz) - footprint.w;
        float pixel = max(fwidth(edge), 1e-6);
        vec3 amber = vec3(1.0, 0.64, 0.22);
        rgb = mix(rgb, amber, 0.27 * smoothstep(-pixel, pixel, edge));
        rgb = mix(rgb, amber, 1.0 - smoothstep(0.35, 1.25, abs(edge) / pixel));
    }
    color = vec4(rgb + sensorLight(), 1);
}
