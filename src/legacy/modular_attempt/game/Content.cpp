#include "Content.h"

const char* BODY_NAMES[] = { "Athletic", "Curvy", "Slim", "Tall" };
const char* HAIR_NAMES[] = { "Bob", "Ponytail", "Short", "Long", "Spiky" };
const char* OUTFIT_NAMES[] = { "Full Suit", "Crop Top", "Sporty", "Street" };
const char* COLOR_NAMES[] = { "Crimson", "Mint", "Violet", "Gold", "Neon", "Black" };
const char* SHOES_NAMES[] = { "Sneakers", "Loafers", "Boots", "Formals", "Sports"};

// LEVEL DEFINITIONS
// ============================================================================
const LevelDef LEVEL_DEFS[3][10] = {
    // Season 1
    {
        { "Cyber District", "Reach the entry of Cyber District (X >= 520)!", 520.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(0, 255, 255) },
        { "Cyber Token Rush", "Collect at least 4 tokens in Cyber District!", 650.0f, 4, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 0, 255) },
        { "Skyline Summit", "Reach the Ultimate Duet Finish (X >= 960)!", 960.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 255, 255) },
        { "Grid Runner", "Finish with average speed > 14m/s!", 500.0f, 0, 0.0f, 0.0f, 0.0f, false, 14.0f, 0, RGB(100, 100, 255) },
        { "Neon Alley", "Collect 5 tokens!", 450.0f, 5, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 100, 255) }
    },
    // Season 2 (Locked until Season 1 completes)
    {
        { "Season 2 Dawn", "Finish the course in under 18 seconds!", 300.0f, 0, 18.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 160, 60) },
        { "Token Hoarder", "Collect at least 5 neon tokens!", 400.0f, 5, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 215, 0) },
        { "Flawless Flow", "Finish with combo flow at least x1.5!", 450.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 50, 150) },
        { "Supercharger", "Maintain at least 85% Sync during the run!", 500.0f, 0, 0.0f, 85.0f, 0.0f, false, 0.0f, 0, RGB(100, 255, 255) },
        { "Stamina Preservation", "Finish with both runners above 75% stamina!", 550.0f, 0, 0.0f, 0.0f, 75.0f, false, 0.0f, 0, RGB(80, 255, 180) },
        { "Velocity Overdrive", "Finish with average X speed above 16m/s!", 600.0f, 0, 0.0f, 0.0f, 0.0f, false, 16.0f, 0, RGB(255, 255, 0) },
        { "Pinnacle Ascent", "Reach the Summit Ascent (X >= 750)!", 750.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(220, 220, 220) },
        { "Ultimate Laser Dodge", "Finish without getting hit by any lasers!", 800.0f, 0, 0.0f, 0.0f, 0.0f, true, 0.0f, 0, RGB(255, 80, 80) },
        { "Dragon Fire Alley", "Collect at least 6 tokens under heavy fire!", 880.0f, 6, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(255, 120, 0) },
        { "Grandmaster Duet", "Finish the complete grandmaster course!", 960.0f, 6, 45.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(0, 255, 150) }
    },
    // Season 3 (Locked until Season 2 completes)
    {
        { "Smog Factory", "Reach the central Silo (X >= 400)!", 400.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(80, 40, 120) },
        { "Gear Grinder", "Maintain flow x1.4 through the gears!", 550.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(120, 60, 40) },
        { "Midnight Transit", "Collect 6 tokens in the dark!", 700.0f, 6, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(40, 40, 100) },
        { "Neon Overflow", "Perform 3 Sync Leaps!", 850.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 3, RGB(255, 0, 255) },
        { "Apex Singularity", "Reach the ultimate industrial peak!", 960.0f, 8, 40.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(200, 50, 255) },
        { "Open District", "Explore the free-roam city architecture!", 99999.0f, 0, 0.0f, 0.0f, 0.0f, false, 0.0f, 0, RGB(100, 255, 100) }
    }

// SHADER SOURCE CODE
// ============================================================================
const char* celVertexShader = 
    "#version 330\n"
    "in vec3 vertexPosition;\n"
    "in vec2 vertexTexCoord;\n"
    "in vec3 vertexNormal;\n"
    "in vec4 vertexColor;\n"
    "uniform mat4 mvp;\n"
    "uniform mat4 matModel;\n"
    "out vec3 fragPosition;\n"
    "out vec2 fragTexCoord;\n"
    "out vec3 fragNormal;\n"
    "out vec4 fragColor;\n"
    "void main() {\n"
    "    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));\n"
    "    fragTexCoord = vertexTexCoord;\n"
    "    fragNormal = normalize(vec3(matModel * vec4(vertexNormal, 0.0)));\n"
    "    fragColor = vertexColor;\n"
    "    gl_Position = mvp * vec4(vertexPosition, 1.0);\n"
    "}\n";

const char* celFragmentShader =
    "#version 330\n"
    "in vec3 fragPosition;\n"
    "in vec2 fragTexCoord;\n"
    "in vec3 fragNormal;\n"
    "in vec4 fragColor;\n"
    "out vec4 finalColor;\n"
    "uniform vec3 lightDir;\n"
    "uniform vec3 viewPos;\n"
    "uniform float wetFactor;\n"
    "uniform int buildingTextureType;\n"
    "float rand(vec2 co){ return fract(sin(dot(co.xy ,vec2(12.9898,78.233))) * 43758.5453); }\n"
    "float brickPattern(vec2 uv, float brickWidth, float brickHeight, vec2 mortarSize) {\n"
    "    vec2 brickUV = uv / vec2(brickWidth, brickHeight);\n"
    "    if (mod(floor(brickUV.y), 2.0) < 0.5) brickUV.x += 0.5;\n"
    "    vec2 brickFrac = fract(brickUV);\n"
    "    if (brickFrac.x < mortarSize.x || brickFrac.y < mortarSize.y) return 0.0;\n"
    "    return 1.0;\n"
    "}\n"
    "float concretePattern(vec2 uv) { return rand(uv * 100.0) * 0.1 + 0.9; }\n"
    "void main() {\n"
    "    vec3 normal = normalize(fragNormal);\n"
    "    vec3 lDir = normalize(lightDir);\n"
    "    vec3 viewDir = normalize(viewPos - fragPosition);\n"
    "    float NdotL = dot(normal, lDir);\n"
    "    float intensity = NdotL * 0.5 + 0.5;\n"
    "    float band = floor(intensity * 5.0) / 5.0 + 0.15;\n"
    "    vec3 diffuse = fragColor.rgb * band;\n"
    "    vec3 halfDir = normalize(lDir + viewDir);\n"
    "    float spec = pow(max(dot(normal, halfDir), 0.0), 32.0);\n"
    "    float specIntensity = spec > 0.5 ? (0.4 + wetFactor * 0.5) : 0.0;\n"
    "    float rim = 1.0 - max(0.0, dot(viewDir, normal));\n"
    "    float rimDot = rim * max(0.0, dot(normal, lDir));\n"
    "    float rimIntensity = pow(rimDot, 5.0) > 0.12 ? 0.35 : 0.0;\n"
    "    vec3 finalDiffuseColor = diffuse;\n"
    "    vec2 worldUV = (abs(normal.y) > 0.8) ? fragPosition.xz : ((abs(normal.x) > 0.8) ? fragPosition.yz : fragPosition.xy);\n"
    "    if (buildingTextureType == 1) {\n"
    "        float brickVal = brickPattern(worldUV * 0.5, 1.5, 0.7, vec2(0.05, 0.08));\n"
    "        finalDiffuseColor *= mix(vec3(0.7), vec3(1.0), brickVal);\n"
    "    } else if (buildingTextureType == 2) {\n"
    "        finalDiffuseColor *= concretePattern(worldUV * 0.2);\n"
    "    }\n"
    "    finalColor = vec4(finalDiffuseColor + vec3(rimIntensity + specIntensity), fragColor.a);\n"
    "}\n";

const char* bloomFragmentShader =
    "#version 330\n"
    "in vec2 fragTexCoord;\n"
    "out vec4 finalColor;\n"
    "uniform sampler2D texture0;\n"
    "uniform float bloomIntensity;\n"
    "uniform float time;\n"
    "uniform float heatHaze;\n"
    "void main() {\n"
    "    vec2 uv = fragTexCoord;\n"
    "    if (heatHaze > 0.01) {\n"
    "        uv.x += sin(uv.y * 20.0 + time * 5.0) * 0.002 * heatHaze;\n"
    "        uv.y += cos(uv.x * 20.0 + time * 5.0) * 0.002 * heatHaze;\n"
    "    }\n"
    "    float amount = 0.0012 * sin(time * 2.0);\n"
    "    vec4 rCol = texture(texture0, uv + vec2(amount, 0.0));\n"
    "    vec4 gCol = texture(texture0, uv);\n"
    "    vec4 bCol = texture(texture0, uv - vec2(amount, 0.0));\n"
    "    vec4 baseColor = vec4(rCol.r, gCol.g, bCol.b, gCol.a);\n"
    "    vec4 sum = vec4(0.0);\n"
    "    float size = 0.0028;\n"
    "    for (int i = -2; i <= 2; i++) {\n"
    "        for (int j = -2; j <= 2; j++) {\n"
    "            vec2 offset = vec2(float(i), float(j)) * size;\n"
    "            vec4 s = texture(texture0, fragTexCoord + offset);\n"
    "            float b = dot(s.rgb, vec3(0.2126, 0.7152, 0.0722));\n"
    "            if (b > 0.45) {\n"
    "                sum += s * (b - 0.45) * 2.2;\n"
    "            }\n"
    "        }\n"
    "    }\n"
    "    vec4 bloom = (sum / 25.0) * bloomIntensity;\n"
    "    vec3 col = baseColor.rgb + bloom.rgb;\n"
    "    vec2 vUv = uv - 0.5;\n"
    "    float vignette = 1.0 - dot(vUv, vUv) * 0.88;\n"
    "    col *= vignette;\n"
