#version 330 core
in vec3 vObjectPosition;
in vec3 vNormal;
in vec3 vWorldPosition;

uniform mat4 uCampusFrame;
uniform bool uSky;
uniform bool uFloor;
uniform bool uReflectionPass;
uniform sampler2D uReflectionTexture;
uniform vec2 uViewportSize;
uniform bool uWireframe;
uniform bool uUseTexture;
uniform sampler2D uLabelTexture;
uniform vec3 uColor;
uniform vec3 uCameraPosition;
uniform float uOpacity;
uniform float uEmissive;
uniform bool uNight;

// Hệ thống đa nguồn sáng (Multiple Light Sources)
struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
    float cutOff;
    float outerCutOff;
    float intensity;
};

uniform DirLight uDirLight;
uniform PointLight uPointLight;
uniform SpotLight uSpotLight;

out vec4 FragColor;

float skyNoise(vec2 p) {
    vec2 cell = floor(p), t = fract(p);
    t = t * t * (3.0 - 2.0 * t);
    float a = fract(sin(dot(cell, vec2(127.1, 311.7))) * 43758.5453);
    float b = fract(sin(dot(cell + vec2(1, 0), vec2(127.1, 311.7))) * 43758.5453);
    float c = fract(sin(dot(cell + vec2(0, 1), vec2(127.1, 311.7))) * 43758.5453);
    float d = fract(sin(dot(cell + vec2(1, 1), vec2(127.1, 311.7))) * 43758.5453);
    return mix(mix(a, b, t.x), mix(c, d, t.x), t.y);
}

// 1. Directional Light: Ánh sáng môi trường / phòng
vec3 calcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 baseColor, float shininess) {
    vec3 lightDir = normalize(-light.direction);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 halfDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfDir), 0.0), shininess);

    vec3 ambient = light.ambient * baseColor;
    vec3 diffuse = light.diffuse * diff * baseColor;
    vec3 specular = light.specular * spec * 0.22;
    return ambient + diffuse + specular;
}

// 2. Point Light: Đèn LED trong khoang máy với độ suy giảm 1 / (kc + kl*d + kq*d^2)
vec3 calcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 baseColor, float shininess) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 halfDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfDir), 0.0), shininess);

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    vec3 ambient = light.ambient * baseColor;
    vec3 diffuse = light.diffuse * diff * baseColor;
    vec3 specular = light.specular * spec * 0.28;

    return (ambient + diffuse + specular) * attenuation;
}

// 3. Spot Light: Đèn rọi hắt vào khay lấy hàng
vec3 calcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 baseColor, float shininess) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 halfDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfDir), 0.0), shininess);

    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    // Nón ánh sáng viền mềm
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float spotFactor = clamp((theta - light.outerCutOff) / max(epsilon, 0.0001), 0.0, 1.0);

    vec3 ambient = light.ambient * baseColor;
    vec3 diffuse = light.diffuse * diff * baseColor;
    vec3 specular = light.specular * spec * 0.35;

    return (ambient + (diffuse + specular) * spotFactor * light.intensity) * attenuation;
}

void main() {
    if (uSky) {
        vec3 direction = normalize(vWorldPosition - uCameraPosition);
        float height = clamp(direction.y, 0.0, 1.0);
        vec2 p = direction.xz / max(direction.y + 0.38, 0.16) * 3.0;
        float clouds = skyNoise(p) * 0.60 + skyNoise(p * 2.4) * 0.28 + skyNoise(p * 5.5) * 0.12;

        if (uNight) {
            // Bầu trời đêm sâu thẳm
            vec3 skyNight = mix(vec3(0.015, 0.025, 0.05), vec3(0.04, 0.06, 0.13), pow(height, 0.45));
            // Ngôi sao lấp lánh (procedural stars)
            float starCell = fract(sin(dot(floor(direction.xyz * 160.0), vec3(12.9898, 78.233, 45.164))) * 43758.5453);
            float star = step(0.988, starCell) * (0.65 + 0.35 * sin(starCell * 30.0 + vWorldPosition.x * 3.0));
            star *= smoothstep(0.04, 0.30, direction.y);
            // Mây đêm nhẹ
            float cloudNight = smoothstep(0.55, 0.80, clouds) * smoothstep(-0.03, 0.35, direction.y) * 0.18;
            vec3 finalNight = skyNight + vec3(star) + vec3(0.06, 0.08, 0.12) * cloudNight;
            FragColor = vec4(finalNight, 1.0);
            return;
        }

        // Bầu trời ban ngày
        vec3 sky = mix(vec3(0.87, 0.92, 0.95), vec3(0.49, 0.71, 0.88), pow(height, 0.6));
        float cloud = smoothstep(0.52, 0.74, clouds) * smoothstep(-0.03, 0.35, direction.y);
        FragColor = vec4(mix(sky, vec3(0.98, 0.98, 0.96), cloud * 0.8), 1.0);
        return;
    }

    vec3 normal = normalize(vNormal);
    vec3 viewDirection = normalize(uCameraPosition - vWorldPosition);
    float shininess = 40.0;

    vec3 baseColor = uColor;
    if (uUseTexture) {
        vec2 uv = vec2(0.5 - atan(vObjectPosition.z, vObjectPosition.x) / 6.2831853, vObjectPosition.y + 0.5);
        baseColor = texture(uLabelTexture, uv).rgb;
    }
    if (uFloor) {
        vec3 campusPosition = vec3(uCampusFrame * vec4(vWorldPosition, 1.0));
        bool brickPath = campusPosition.z > 0.8 && abs(campusPosition.x) < 9.0;
        vec2 grid = (campusPosition.xz + vec2(19.0, 6.0)) / 1.5;
        if (brickPath) {
            grid = campusPosition.xz / vec2(0.9, 0.45);
            grid.x += mod(floor(grid.y), 2.0) * 0.5;
            baseColor = vec3(0.64, 0.43, 0.33);
        }
        vec2 tile = fract(grid);
        vec2 edge = min(tile, 1.0 - tile);
        float grout = 1.0 - smoothstep(0.004, 0.011, min(edge.x, edge.y));
        float grain = fract(sin(dot(vWorldPosition.xz, vec2(127.1, 311.7))) * 43758.54);
        baseColor = mix(baseColor + (grain - 0.5) * 0.012, vec3(0.66, 0.69, 0.66), grout * 0.55);
        shininess = 65.0;
    }

    // Kết hợp 3 loại nguồn sáng: Directional + Point + Spot
    vec3 litColor = calcDirLight(uDirLight, normal, viewDirection, baseColor, shininess);
    litColor += calcPointLight(uPointLight, normal, vWorldPosition, viewDirection, baseColor, shininess);
    litColor += calcSpotLight(uSpotLight, normal, vWorldPosition, viewDirection, baseColor, shininess);

    litColor += uColor * uEmissive;
    // Boost brightness in night mode so the two light columns stay bright
    if (uNight) {
        litColor *= 2.0;
    }

    if (uFloor && !uReflectionPass && !uWireframe) {
        vec2 uv = gl_FragCoord.xy / uViewportSize;
        vec2 blur = vec2(2.5) / uViewportSize;
        vec3 reflected = texture(uReflectionTexture, uv).rgb * 0.4;
        reflected += texture(uReflectionTexture, uv + vec2(blur.x, 0)).rgb * 0.15;
        reflected += texture(uReflectionTexture, uv - vec2(blur.x, 0)).rgb * 0.15;
        reflected += texture(uReflectionTexture, uv + vec2(0, blur.y)).rgb * 0.15;
        reflected += texture(uReflectionTexture, uv - vec2(0, blur.y)).rgb * 0.15;
        float fresnel = pow(1.0 - max(dot(normal, viewDirection), 0.0), 3.0);
        float refWeight = uNight ? (0.05 + 0.08 * fresnel) : (0.035 + 0.04 * fresnel);
        litColor = mix(litColor, reflected, refWeight);
    }
    if (uWireframe) litColor = vec3(0.12, 0.36, 0.29);
    FragColor = vec4(litColor, uOpacity);
}
