#ifndef _globeViewer_h_
#define _globeViewer_h_

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif


#include <glad/glad.h>
#include <SFML/Graphics.hpp>
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>

#include "tessellation.h"
#include "tectonics.h"
#include "constants.h"

struct GPUCellVisual
{
  float_t elevation;
  float_t r, g, b;
};

class globeViewer
{
public:
  globeViewer(uint32_t width = 750, uint32_t height = 750);
  ~globeViewer();

  bool isOpen() const { return m_window.isOpen(); }
  void handleEvents();
  void initMesh(const tessellation* pTess);
  void updateVisuals(tectonics& tec, bool viewPlates, const std::vector<sf::Color>& cellColors);
  void render();
  void resetView();

  void setReliefScale(float_t scale) { m_reliefScale = scale; }

private:
  sf::RenderWindow m_window;

  // OpenGL 4.4 objects
  GLuint m_program = 0;
  GLuint m_vao = 0;
  GLuint m_staticVbo = 0;   // Static unit sphere positions
  GLuint m_dynamicVbo = 0;  // Dynamic per-vertex elevation + RGB color
  GLuint m_ebo = 0;

  std::vector<globeVertex>   m_meshVerts;
  std::vector<GPUCellVisual> m_gpuVisuals;
  GLsizei                    m_indexCount = 0;

  // Camera & arbitrary trackball orientation (3x3 rotation matrix avoids gimbal lock)
  float_t m_camDistance = 2.8f;
  float_t m_reliefScale = 0.08f;
  bool    m_dragging = false;
  sf::Vector2i m_lastMouse{ 0, 0 };
  float_t m_rotMat[9] = {
    1.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 1.0f
  };

  void initGL();
  void rotateTrackball(float_t dx, float_t dy);
  static void buildPerspective(float_t fovRad, float_t aspect, float_t zNear, float_t zFar, float_t out[16]);

  static std::string readShaderFile(const std::string& filePath);
  static GLuint compileShaderFromFile(GLenum type, const std::string& filePath);
  static bool checkProgramStatus(GLuint program, GLenum pname, const char* stageLabel);
  static void APIENTRY glDebugCallback(GLenum source, GLenum type, GLuint id, GLenum severity,
    GLsizei length, const GLchar* message, const void* userParam);



};

#endif

