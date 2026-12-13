#version 460 core

in vec3 vNormalWorld;
in vec3 vColor;
in float vElevation;

out vec4 FragColor;

void main()
{
  vec3 N = normalize(vNormalWorld);
  vec3 lightDir = normalize(vec3(0.6, 0.5, 0.8));

  float diff = max(dot(N, lightDir), 0.0);
  float lighting = 0.22 + 0.85 * diff;

  vec3 viewDir = vec3(0.0, 0.0, 1.0);
  float rim = pow(1.0 - max(dot(N, viewDir), 0.0), 3.0);
  vec3 rimTint = vec3(0.15, 0.35, 0.65) * rim * 0.45;

  FragColor = vec4(vColor * lighting + rimTint, 1.0);
}
