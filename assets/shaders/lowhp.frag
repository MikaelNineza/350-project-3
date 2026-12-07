uniform sampler2D texture;
uniform float t;

void main() {
    vec4 transp = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    float t2 = (sin(t * 4.0) + 1.0) / 2.0;
    vec3 colour = mix(transp.rgb, vec3(1, 0, 0), t2*0.5);
    gl_FragColor = vec4(colour, transp.a);
}