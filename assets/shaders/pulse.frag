uniform sampler2D texture;
uniform float time;

// pulses brighter and back, for pickups
void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    float glow = 0.25 * (sin(time * 6.0) + 1.0);
    gl_FragColor = gl_Color * vec4(pixel.rgb + glow, pixel.a);
}
