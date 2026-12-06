uniform sampler2D texture;
uniform float time;
uniform vec2 lightPos;
uniform float lightRadius;

// black except a soft circle around the light
void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    float radius = lightRadius * (1.0 + 0.03 * sin(time * 8.0));
    float distanceToLight = distance(gl_FragCoord.xy, lightPos);
    // clear in the inner half, fully dark at the edge
    float darkness = smoothstep(radius * 0.5, radius, distanceToLight);
    gl_FragColor = vec4(0.0, 0.0, 0.0, darkness * pixel.a * gl_Color.a);
}
