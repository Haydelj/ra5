#version 330 core

uniform vec2 res;
uniform vec2 tex_res;
uniform sampler2D tex;

out vec4 FragColor;

void main()
{
    vec2 uv = gl_FragCoord.xy / res;
    uv -= 0.5;
    uv.y = -uv.y;
    uv.x *= res.x / res.y * tex_res.y / tex_res.x;
    uv *= 1.2f;
    uv += 0.5;
    FragColor = vec4(texture(tex, uv).rgb, 1.0);
}