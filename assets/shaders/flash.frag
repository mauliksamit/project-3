uniform sampler2D texture;
uniform float time;

// flashes white on and off, used when the door opens
void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    vec3 color = pixel.rgb;
    if (sin(time * 30.0) > 0.0) {
        color = vec3(1.0);
    }
    gl_FragColor = gl_Color * vec4(color, pixel.a);
}
