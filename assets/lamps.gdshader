shader_type canvas_item;
render_mode unshaded;

// Cover the baked-in lamp and the streak it casts across the platform.
uniform bool near_lamp = false;
void fragment() {
    vec2 p = floor(UV * vec2(748., 414.) * .5) * 2.;
    vec2 bulb = near_lamp ? vec2(643., 134.) : vec2(521., 196.);
    vec2 pool = near_lamp ? vec2(639., 389.) : vec2(519., 378.);
    float core = 1. - smoothstep(18., 108., length(p - bulb));
    float reflection = 1. - smoothstep(16., 95., length((p - pool) * vec2(1.3, .68)));
    float shade = mix(.38, .99, max(core, reflection));
    COLOR = vec4(.022, .043, .064, COLOR.a * shade);
}
