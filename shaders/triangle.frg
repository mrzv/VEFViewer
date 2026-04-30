#version 330
out vec4 clr;
uniform vec4 color;
uniform float wireframe;
smooth in vec4 position_;
void main()
{
    vec3 ec_normal = normalize(cross(dFdx(vec3(position_)), dFdy(vec3(position_))));
    clr.rgb = abs(vec3(color) * ec_normal[2]);
    float depth = ((position_.z / position_.w) + 1.0) * 0.5;
    clr.rgb = max(clr.rgb, vec3(color) * wireframe * (1 - depth));

    clr.a   = color.a;
}
