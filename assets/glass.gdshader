shader_type canvas_item;
render_mode unshaded;

float streaks(vec2 p, float columns, float speed) {
    p.x += p.y * 0.18;
    float lane = floor(p.x * columns);
    float seed = fract(sin(lane * 37.17) * 4135.41);
    float y = fract(p.y * 1.4 - TIME * speed * (0.62 + seed) + seed * 37.0);
    float dx = abs(fract(p.x * columns) - seed);
    return (1.0 - smoothstep(0.0, 0.07, dx)) *
        smoothstep(0.91, 0.996, y) * (0.2 + seed * 0.8);
}
void fragment() {
    vec2 p = floor(UV * vec2(374.,207.)) / vec2(374.,207.);
    float rain = streaks(p, 67., 0.91) + streaks(p, 106., 1.44);
    float glow = max(0.,1. - length((p - vec2(0.86,0.32))*vec2(5.,3.)));
    glow *= glow * (0.11 + 0.025 * sin(TIME*3.1));
    COLOR = vec4(mix(vec3(.70,.82,.88), vec3(1.,.68,.23), step(.003,glow)), rain*.32+glow);
}
