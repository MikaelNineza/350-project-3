uniform sampler2D texture;

void main() {
    vec4 transp = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    gl_FragColor = vec4(1.0, 1.0, 1.0, transp.a);
}