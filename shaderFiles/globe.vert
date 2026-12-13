#version 460 core

layout(location = 0) in vec3 aUnitPos;
layout(location = 1) in float aElevation;
layout(location = 2) in vec3 aColor;

uniform mat4 uProj;
uniform mat4 uView;
uniform mat3 uModelRot;
uniform float uReliefScale;

out vec3 vNormalWorld;
out vec3 vColor;
out float vElevation;

void main()
{
  float radius = 1.0 + aElevation * uReliefScale;
  vec3 worldPos = uModelRot * (aUnitPos * radius);

  vNormalWorld = normalize(uModelRot * aUnitPos);
  vColor = aColor;
  vElevation = aElevation;

  gl_Position = uProj * uView * vec4(worldPos, 1.0);
}
