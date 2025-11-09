#version 330 core

out vec4 FragColor;
in vec2 v_texCoord;

uniform vec2 u_resolution;
uniform float u_time;
uniform sampler2D u_jar_tex;
uniform bool u_use_procedural_jar;
uniform bool u_lowpower;

// --- Performance Knobs ---
#define SMOKE_OCTAVES 4

// --- FBM (Fractal Brownian Motion) Noise ---
float random(vec2 st) {
    return fract(sin(dot(st.xy, vec2(12.9898, 78.233))) * 43758.5453123);
}

float noise(vec2 st) {
    vec2 i = floor(st);
    vec2 f = fract(st);
    float a = random(i);
    float b = random(i + vec2(1.0, 0.0));
    float c = random(i + vec2(0.0, 1.0));
    float d = random(i + vec2(1.0, 1.0));
    vec2 u = f * f * (3.0 - 2.0 * f);
    return mix(a, b, u.x) + (c - a) * u.y * (1.0 - u.x) + (d - b) * u.y * u.x;
}

float fbm(vec2 st) {
    float value = 0.0;
    float amplitude = 0.5;
    float frequency = 0.0;
    int octaves = u_lowpower ? SMOKE_OCTAVES / 2 : SMOKE_OCTAVES;
    for (int i = 0; i < octaves; i++) {
        value += amplitude * noise(st);
        st *= 2.0;
        amplitude *= 0.5;
    }
    return value;
}

// --- Scene Components ---

// Procedural Jar (fallback if texture extraction fails)
float procedural_jar(vec2 uv) {
    uv -= vec2(0.75, 0.2); // Position jar
    uv.x *= 0.7; // Aspect ratio

    float body = smoothstep(0.25, 0.245, length(uv - vec2(0.0, -0.15)));
    float neck = smoothstep(0.1, 0.095, length(uv - vec2(0.0, 0.2))) - smoothstep(0.15, 0.145, length(uv - vec2(0.0, 0.3)));
    float rim = smoothstep(0.12, 0.115, length(uv - vec2(0.0, 0.35))) - smoothstep(0.14, 0.135, length(uv - vec2(0.0, 0.35)));

    float jar_shape = clamp(body + neck + rim, 0.0, 1.0);

    // Add some subtle glass reflections (cheap fresnel)
    float fresnel = pow(1.0 - abs(uv.x / 0.25), 5.0) * 0.1;

    return jar_shape * 0.4 + fresnel;
}

// Embers
vec3 embers(vec2 uv, float die_out_factor) {
    vec2 ember_uv = uv * 4.0;
    ember_uv.y += u_time * 0.05;

    float ember_fbm = fbm(ember_uv);
    ember_fbm = smoothstep(0.5, 0.6, ember_fbm);

    vec3 ember_color1 = vec3(1.0, 0.2, 0.05);
    vec3 ember_color2 = vec3(0.9, 0.4, 0.1);

    vec3 final_ember_color = mix(ember_color1, ember_color2, random(uv));
    final_ember_color *= ember_fbm * die_out_factor;

    // Confine embers to jar bottom
    final_ember_color *= smoothstep(0.1, 0.0, uv.y - 0.25);

    return final_ember_color;
}

// Flame
float flame(vec2 uv, float die_out_factor) {
    uv.y -= 0.25; // position above embers
    float flame_shape = smoothstep(0.1, 0.0, abs(uv.x - 0.75) + uv.y * 0.5);
    return flame_shape * die_out_factor * 0.5;
}

// Smoke
vec3 smoke(vec2 uv) {
    // Advection
    uv.y += u_time * 0.1;
    uv.x += sin(u_time * 0.05 + uv.y * 2.0) * 0.05; // Gentle wind

    // Two layers of smoke for volume
    float smoke1 = fbm(uv * 2.0);
    smoke1 = smoothstep(0.4, 0.7, smoke1);

    uv.y += 10.0 + u_time * 0.05;
    uv.x += 0.1;
    float smoke2 = fbm(uv * 3.0);
    smoke2 = smoothstep(0.5, 0.8, smoke2);

    float smoke_val = smoke1 * 0.7 + smoke2 * 0.3;

    // Dissipation with height
    smoke_val *= smoothstep(1.0, 0.2, v_texCoord.y);

    return vec3(smoke_val) * 0.9; // White smoke
}

void main() {
    vec2 uv = v_texCoord;

    // --- Master Control ---
    float time_hash = random(vec2(floor(u_time * 0.5), 0.0));
    float die_out_factor = smoothstep(0.4, 0.5, time_hash); // Occasional die-out
    die_out_factor = mix(0.5, 1.0, die_out_factor);

    // --- Render Components ---
    float jar_mask;
    vec3 final_color = vec3(0.0);

    if (u_use_procedural_jar) {
        jar_mask = procedural_jar(uv);
    } else {
        // Adjust texture coordinates to match the procedural jar's position and scale
        vec2 tex_uv = (uv - vec2(0.75, 0.2)) / vec2(0.7, 1.0) * vec2(1.0, 1.0) + vec2(0.5, 0.5);
        jar_mask = texture(u_jar_tex, tex_uv).a;
    }

    vec2 jar_space_uv = (uv - vec2(0.75, 0.2)) / vec2(0.25, 0.3);

    // Embers are inside the jar
    vec3 ember_col = embers(jar_space_uv, die_out_factor);
    final_color = mix(final_color, ember_col, smoothstep(0.1, 0.11, jar_mask));

    // Flame is above embers
    float flame_val = flame(uv, die_out_factor);
    final_color += vec3(1.0, 0.3, 0.0) * flame_val;

    // Smoke rises from the jar
    vec3 smoke_col = smoke(uv);
    final_color = max(final_color, smoke_col); // Use max for additive blending effect of smoke

    // Composite jar on top
    final_color = mix(final_color, vec3(0.2, 0.2, 0.25), jar_mask * 0.5); // Jar glass color

    FragColor = vec4(final_color, 1.0);
}
