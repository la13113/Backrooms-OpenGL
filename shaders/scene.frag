#version 330 core
in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
out vec4 FragColor;

uniform vec3 cameraPos;
uniform vec3 lightPos0;
uniform vec3 lightColor0;
uniform vec3 lightPos1;
uniform vec3 lightColor1;
uniform float fogDensity;
uniform vec3 fogColor;
uniform float time;

// 生成程序化噪声
float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}
float noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f*f*(3.0-2.0*f);
    float a = hash(i), b = hash(i+vec2(1,0)), c = hash(i+vec2(0,1)), d = hash(i+vec2(1,1));
    return mix(mix(a,b,f.x), mix(c,d,f.x), f.y);
}

vec3 calcLight(vec3 lightPos, vec3 lightColor, vec3 N, vec3 albedo) {
    vec3 L = lightPos - FragPos;
    float d = length(L);
    vec3 Ld = normalize(L);
    float diff = max(dot(N, Ld), 0.0);
    float att = 1.0 / (1.0 + 0.09 * d + 0.032 * d * d);
    return albedo * lightColor * diff * att;
}

void main() {
    vec3 N = normalize(Normal);
    
    vec2 uv = FragPos.xz;
    if (abs(N.y) < 0.5) uv = vec2(FragPos.x + FragPos.z, FragPos.y);
    
    vec3 albedo;
    // 区分地板、天花板和墙壁，使用不同的程序化纹理
    if (N.y > 0.7) {
        float g = noise(uv * 10.0);
        albedo = vec3(0.25, 0.22, 0.18) + g * 0.08; // 地毯质感
    } else if (N.y < -0.7) {
        float grid = max(smoothstep(0.0, 0.02, abs(fract(uv.x*1.0)-0.5)-0.48),
                         smoothstep(0.0, 0.02, abs(fract(uv.y*1.0)-0.5)-0.48));
        albedo = vec3(0.85) - grid * 0.1; // 天花板格子
    } else {
        float stripe = smoothstep(0.45, 0.5, fract(uv.x * 4.0)) * 0.1;
        albedo = vec3(0.75, 0.70, 0.55) - stripe + noise(uv * 5.0) * 0.05; // 黄墙纸
    }

    // 组合光源
    vec3 color = albedo * 0.1;
    color += calcLight(lightPos0, lightColor0, N, albedo);
    color += calcLight(lightPos1, lightColor1, N, albedo);

    // 雾效
    float dist = length(cameraPos - FragPos);
    float fogFactor = 1.0 - exp(-fogDensity * fogDensity * dist * dist);
    fogFactor = clamp(fogFactor, 0.0, 1.0);
    color = mix(color, fogColor, fogFactor);

    FragColor = vec4(color, 1.0);
}