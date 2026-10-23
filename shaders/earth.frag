#version 410 core
in vec3 world;
in vec2 uv;
out vec4 color;
uniform sampler2D surfaceMap;
uniform vec3 eye;
uniform vec2 resolution;
uniform mat4 inverseVP;
uniform bool sky;
uniform bool stars;
uniform bvec3 weather;
uniform sampler2D currentMap;
uniform sampler2D previousMap;
uniform sampler2D rainMap;
uniform bool spacecraft;
in vec3 surfaceColor;
uniform bool atmosphere;
uniform vec3 sun;
uniform vec4 footprint;
uniform bool cone;
noperspective in vec3 coneCoord;
const vec3 air = vec3(0.12, 0.45, 1.0);

void main() {
    if (stars) {
        vec2 d = gl_PointCoord - 0.5;
        color = vec4(surfaceColor * exp(-24.0*dot(d,d)),1.0);
        return;
    }
    if (cone) {
        // The cone is drawn as a translucent shell, with a soft silhouette.
        float along = clamp(coneCoord.z, 0.0, 1.0);
        float facing = abs(dot(coneCoord.xy / max(along, 1e-5), vec2(1,0)));
        float highlight = pow(1.0 - min(facing, 1.0), 3.0);
        color = vec4(1.0, 0.60 + highlight * 0.17, 0.18, 0.11 + 0.13*(1.0-along) + 0.21*highlight);
        return;
    }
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
        vec3 space = vec3(0.008,0.014,0.03);
        if (atmosphere && dot(eye, ray) < 0.0) space += air * day * 0.75 * exp(-height * 82.0);
        color = vec4(space, 1);
        return;
    }
    vec3 n = normalize(world);
    float mu = dot(n, sun);
    float daylight = smoothstep(-0.09, 0.13, mu);
    vec3 albedo = texture(surfaceMap, uv).rgb;
    if (weather.y) {
        vec4 data = texture(previousMap,uv);
        albedo = mix(albedo,data.rgb,data.a);
    }
    if (weather.x) {
        vec4 data = texture(currentMap,uv);
        albedo = mix(albedo,data.rgb,data.a);
    }
    vec3 lit = albedo * (0.009 + daylight * (0.15 + 0.95 * max(mu, 0.0)));
    float rim = 1.0 - max(dot(n, normalize(eye - world)), 0.0);
    if (atmosphere) lit += pow(air, vec3(2.2)) * pow(rim, 4.0) * daylight * 0.7;
    vec3 rgb = pow(lit, vec3(1.0 / 2.2));
    if (weather.z) {
        vec4 data = texture(rainMap,uv);
        rgb = mix(rgb,pow(data.rgb,vec3(1./2.2)),.78*data.a);
    }
    if (footprint.w <= 1.0) {
        float edge = dot(n, footprint.xyz) - footprint.w;
        float pixel = max(fwidth(edge), 1e-6);
        vec3 amber = vec3(1.0, 0.64, 0.22);
        rgb = mix(rgb, amber, 0.27 * smoothstep(-pixel, pixel, edge));
        rgb = mix(rgb, amber, 1.0 - smoothstep(0.35, 1.25, abs(edge) / pixel));
    }
    color = vec4(rgb, 1);
}
