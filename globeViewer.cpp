#include "globeViewer.h"

#include <glad/glad.h>
#include <SFML/Graphics.hpp>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>

#include "tessellation.h"
#include "tectonics.h"
#include "constants.h"

#include "globeViewer.h"
#include "logger.h"
#include <cstring>

static const char* VERT_SHADER_SRC = R"glsl(
#version 440 core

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
  // Displace radius along unit normal for 3D mountains and ocean trenches
  float radius = 1.0 + aElevation * uReliefScale;
  vec3 worldPos = uModelRot * (aUnitPos * radius);

  vNormalWorld = normalize(uModelRot * aUnitPos);
  vColor = aColor;
  vElevation = aElevation;

  gl_Position = uProj * uView * vec4(worldPos, 1.0);
}
)glsl";

static const char* FRAG_SHADER_SRC = R"glsl(
#version 440 core

in vec3 vNormalWorld;
in vec3 vColor;
in float vElevation;

out vec4 FragColor;

void main()
{
  vec3 N = normalize(vNormalWorld);
  vec3 lightDir = normalize(vec3(0.6, 0.5, 0.8));

  // Soft directional lighting + ambient term
  float diff = max(dot(N, lightDir), 0.0);
  float lighting = 0.22 + 0.85 * diff;

  // Subtle rim highlight on atmosphere edge
  vec3 viewDir = vec3(0.0, 0.0, 1.0);
  float rim = pow(1.0 - max(dot(N, viewDir), 0.0), 3.0);
  vec3 rimTint = vec3(0.15, 0.35, 0.65) * rim * 0.45;

  FragColor = vec4(vColor * lighting + rimTint, 1.0);
}
)glsl";

globeViewer::globeViewer(uint32_t width, uint32_t height)
{
  sf::ContextSettings settings;
  settings.depthBits = 24;
  settings.stencilBits = 8;
  settings.antiAliasingLevel = 4;
  settings.majorVersion = 4;
  settings.minorVersion = 6;
  settings.attributeFlags = sf::ContextSettings::Core;

  m_window.create(sf::VideoMode({ width, height }), "3D Tectonic Globe (OpenGL 4.6)", sf::Style::Default, sf::State::Windowed, settings);
  m_window.setFramerateLimit(60);

  if (!m_window.setActive(true))
  {
    CLogger::getInstance()->outMsg(0, CLogger::level::ERR, "Failed to activate OpenGL 4.6 context");
    return;
  }

  if (!gladLoadGL())
  {
    CLogger::getInstance()->outMsg(0, CLogger::level::ERR, "Failed to initialize GLAD for OpenGL 4.6");
    return;
  }

  initGL();
}

globeViewer::~globeViewer()
{
  if (m_window.isOpen())
  {
    if (m_window.isOpen() && m_window.setActive(true))
    {
      glDeleteProgram(m_program);
      glDeleteVertexArrays(1, &m_vao);
      glDeleteBuffers(1, &m_staticVbo);
      glDeleteBuffers(1, &m_dynamicVbo);
      glDeleteBuffers(1, &m_ebo);
    }
    else
    {
      CLogger::getInstance()->outMsg(0, CLogger::level::WARNING, "failed to active globe window");
    }
  }
}

void globeViewer::initGL()
{
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_CULL_FACE);
  glCullFace(GL_BACK);

  auto compileShader = [](GLenum type, const char* src) -> GLuint {
    GLuint s = glCreateShader(type);
    glShaderSource(s, 1, &src, nullptr);
    glCompileShader(s);
    GLint ok = 0;
    glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
      char log[512];
      glGetShaderInfoLog(s, sizeof(log), nullptr, log);
      CLogger::getInstance()->outMsg(0, CLogger::level::ERR, "Shader compile error: %s", log);
    }
    return s;
    };

  GLuint vs = compileShader(GL_VERTEX_SHADER, VERT_SHADER_SRC);
  GLuint fs = compileShader(GL_FRAGMENT_SHADER, FRAG_SHADER_SRC);

  m_program = glCreateProgram();
  glAttachShader(m_program, vs);
  glAttachShader(m_program, fs);
  glLinkProgram(m_program);

  glDeleteShader(vs);
  glDeleteShader(fs);
}

void globeViewer::initMesh(const tessellation* pTess)
{
  if (!m_window.setActive(true))
  {
    CLogger::getInstance()->outMsg(0, CLogger::level::WARNING, "failed to activate globe window context");
    return;
  }

  std::vector<uint32_t> indices;
  pTess->buildGlobeMesh(m_meshVerts, indices);
  m_indexCount = static_cast<GLsizei>(indices.size());

  std::vector<sf::Vector3f> unitPositions(m_meshVerts.size());
  for (size_t i = 0; i < m_meshVerts.size(); ++i)
    unitPositions[i] = m_meshVerts[i].pos;

  m_gpuVisuals.resize(m_meshVerts.size(), { 0.0f, 0.2f, 0.4f, 0.8f });

  // OpenGL 4.4 Direct State Access (DSA) setup
  glCreateVertexArrays(1, &m_vao);
  glCreateBuffers(1, &m_staticVbo);
  glCreateBuffers(1, &m_dynamicVbo);
  glCreateBuffers(1, &m_ebo);

  glNamedBufferStorage(m_staticVbo, unitPositions.size() * sizeof(sf::Vector3f), unitPositions.data(), 0);
  glNamedBufferStorage(m_dynamicVbo, m_gpuVisuals.size() * sizeof(GPUCellVisual), m_gpuVisuals.data(), GL_DYNAMIC_STORAGE_BIT);
  glNamedBufferStorage(m_ebo, indices.size() * sizeof(uint32_t), indices.data(), 0);

  glVertexArrayElementBuffer(m_vao, m_ebo);

  // Binding 0: static unit sphere position
  glVertexArrayVertexBuffer(m_vao, 0, m_staticVbo, 0, sizeof(sf::Vector3f));
  glEnableVertexArrayAttrib(m_vao, 0);
  glVertexArrayAttribFormat(m_vao, 0, 3, GL_FLOAT, GL_FALSE, 0);
  glVertexArrayAttribBinding(m_vao, 0, 0);

  // Binding 1: dynamic elevation (location 1) + RGB color (location 2)
  glVertexArrayVertexBuffer(m_vao, 1, m_dynamicVbo, 0, sizeof(GPUCellVisual));

  glEnableVertexArrayAttrib(m_vao, 1);
  glVertexArrayAttribFormat(m_vao, 1, 1, GL_FLOAT, GL_FALSE, offsetof(GPUCellVisual, elevation));
  glVertexArrayAttribBinding(m_vao, 1, 1);

  glEnableVertexArrayAttrib(m_vao, 2);
  glVertexArrayAttribFormat(m_vao, 2, 3, GL_FLOAT, GL_FALSE, offsetof(GPUCellVisual, r));
  glVertexArrayAttribBinding(m_vao, 2, 1);
}

void globeViewer::updateVisuals(tectonics& tec, bool viewPlates, const std::vector<sf::Color>& cellColors)
{
  if (!m_window.isOpen() || m_meshVerts.empty())
    return;

  if (!m_window.setActive(true))
  {
    CLogger::getInstance()->outMsg(0, CLogger::level::WARNING, "failed to activate globe window context");
    return;
  }

  for (size_t i = 0; i < m_meshVerts.size(); ++i)
  {
    int32_t cIdx = m_meshVerts[i].cellIdx;
    cell c = tec.getCell(cIdx);
    sf::Color col = cellColors[cIdx];

    m_gpuVisuals[i] = {
      c.elevation,
      col.r / 255.0f,
      col.g / 255.0f,
      col.b / 255.0f
    };
  }

  glNamedBufferSubData(m_dynamicVbo, 0, m_gpuVisuals.size() * sizeof(GPUCellVisual), m_gpuVisuals.data());
}

void globeViewer::handleEvents()
{
  if (!m_window.isOpen())
    return;

  while (const auto event = m_window.pollEvent())
  {
    if (event->is<sf::Event::Closed>())
    {
      m_window.close();
    }
    else if (const auto* resized = event->getIf<sf::Event::Resized>())
    {
      if (m_window.setActive(true))
      {
        glViewport(0, 0, resized->size.x, resized->size.y);
      }
    }
    else if (const auto* mouseBtn = event->getIf<sf::Event::MouseButtonPressed>())
    {
      if (mouseBtn->button == sf::Mouse::Button::Left)
      {
        m_dragging = true;
        m_lastMouse = mouseBtn->position;
      }
    }
    else if (const auto* mouseRel = event->getIf<sf::Event::MouseButtonReleased>())
    {
      if (mouseRel->button == sf::Mouse::Button::Left)
        m_dragging = false;
    }
    else if (const auto* mouseMove = event->getIf<sf::Event::MouseMoved>())
    {
      if (m_dragging)
      {
        float_t dx = static_cast<float_t>(mouseMove->position.x - m_lastMouse.x);
        float_t dy = static_cast<float_t>(mouseMove->position.y - m_lastMouse.y);
        m_lastMouse = mouseMove->position;
        rotateTrackball(dx * 0.007f, dy * 0.007f);
      }
    }
    else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>())
    {
      m_camDistance = std::clamp(m_camDistance - wheel->delta * 0.2f, 1.25f, 6.0f);
    }
  }
}

void globeViewer::rotateTrackball(float_t dYaw, float_t dPitch)
{
  // Incremental screen-space rotation around world Y (horizontal drag) and world X (vertical drag)
  float_t cy = std::cos(dYaw), sy = std::sin(dYaw);
  float_t cx = std::cos(dPitch), sx = std::sin(dPitch);

  // R_delta = Rx(dPitch) * Ry(dYaw)
  float_t d[9] = {
     cy,       0.0f, sy,
     sx * sy,  cx,  -sx * cy,
    -cx * sy,  sx,   cx * cy
  };

  // Left-multiply m_rotMat = R_delta * m_rotMat so drag always aligns with screen axes
  float_t res[9] = {};
  for (int r = 0; r < 3; ++r)
    for (int c = 0; c < 3; ++c)
      for (int k = 0; k < 3; ++k)
        res[r * 3 + c] += d[r * 3 + k] * m_rotMat[k * 3 + c];

  std::memcpy(m_rotMat, res, sizeof(m_rotMat));
}

void globeViewer::buildPerspective(float_t fovRad, float_t aspect, float_t zNear, float_t zFar, float_t out[16])
{
  std::memset(out, 0, 16 * sizeof(float_t));
  float_t f = 1.0f / std::tan(fovRad * 0.5f);
  out[0] = f / aspect;
  out[5] = f;
  out[10] = (zFar + zNear) / (zNear - zFar);
  out[11] = -1.0f;
  out[14] = (2.0f * zFar * zNear) / (zNear - zFar);
}

void globeViewer::render()
{
  if (!m_window.isOpen())
    return;

  if (!m_window.setActive(true))
  {
    CLogger::getInstance()->outMsg(0, CLogger::level::WARNING, "failed to activate globe window context");
    return;
  }
  glClearColor(0.03f, 0.04f, 0.07f, 1.0f);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glUseProgram(m_program);

  auto sz = m_window.getSize();
  float_t aspect = (sz.y > 0) ? (static_cast<float_t>(sz.x) / static_cast<float_t>(sz.y)) : 1.0f;

  float_t proj[16];
  buildPerspective(45.0f * static_cast<float_t>(DEG2RAD), aspect, 0.1f, 50.0f, proj);

  // Camera sits at (0, 0, +m_camDistance) looking toward origin
  float_t view[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, -m_camDistance, 1.0f
  };

  // Transpose row-major m_rotMat to column-major for GLSL mat3
  float_t rotColMajor[9] = {
    m_rotMat[0], m_rotMat[3], m_rotMat[6],
    m_rotMat[1], m_rotMat[4], m_rotMat[7],
    m_rotMat[2], m_rotMat[5], m_rotMat[8]
  };

  glUniformMatrix4fv(glGetUniformLocation(m_program, "uProj"), 1, GL_FALSE, proj);
  glUniformMatrix4fv(glGetUniformLocation(m_program, "uView"), 1, GL_FALSE, view);
  glUniformMatrix3fv(glGetUniformLocation(m_program, "uModelRot"), 1, GL_FALSE, rotColMajor);
  glUniform1f(glGetUniformLocation(m_program, "uReliefScale"), m_reliefScale);

  glBindVertexArray(m_vao);
  glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);

  m_window.display();
}
