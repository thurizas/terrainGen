#ifndef _icosaTess_h_
#define _icosaTess_h_

#include "tessellation.h"
#include "common.h"
#include "constants.h"
#include <array>
#include <vector>
#include <span>

class icosaTess : public tessellation
{
public:
  explicit icosaTess(int32_t subDivisions = 5);
  ~icosaTess();

  std::string getName() const override { return "icosahedral"; }
  int32_t getCellCount() const override { return static_cast<int32_t>(m_leafFaces.size()); }

  void initCells(std::vector<cell>& grid) const override;
  int32_t vecToCellIndex(const sf::Vector3f& v) const override;
  float_t sampleElevation(const std::vector<cell>& grid, const sf::Vector3f& v) const override;
  std::span<const int32_t> getNeighbors(int32_t cellIdx) const override;

  void getCellPolygon(int32_t cellIdx,std::vector<std::pair<double_t, double_t>>& outVertices) const override;
  void getCellUniqueEdges(int32_t cellIdx,std::vector<cellEdge>& outEdges) const override;

  int32_t getCellFaceHint(int32_t cellIdx) const override;

  void buildGlobeMesh(std::vector<globeVertex>& outVerticies, std::vector<uint32_t>& outIndicies) const override;
  

private:
  struct TriNode
  {
    std::array<int32_t, 3> v;         // Vertex indices into m_vertices
    std::array<int32_t, 4> children;  // Child TriNode indices (-1 if leaf)
    int32_t baseFace = -1;            // Root icosahedron face [0,19]
    int32_t leafIdx = -1;             // Index into m_leafFaces (if leaf)
  };

  struct LeafFace
  {
    std::array<int32_t, 3> v;                                 // Vertex indices into m_vertices
    std::array<int32_t, 3> neighbors;                         // Adjacent leaf face indices
    int32_t baseFace = -1;                                    // Root icosahedron face [0,19]
    sf::Vector3f centroid;                                    // Normalized 3D center
    std::array<std::pair<double_t, double_t>, 3> latLonVerts; // Unwrapped (lat, lon)
  };

  int32_t m_subdivisions;
  std::vector<sf::Vector3f> m_vertices;
  std::vector<TriNode>      m_nodes;
  std::vector<LeafFace>     m_leafFaces;

  void buildMesh();
  void buildAdjacency();

  static sf::Vector3f normalize(const sf::Vector3f& v);
  static float_t dot(const sf::Vector3f& a, const sf::Vector3f& b);
  static sf::Vector3f cross(const sf::Vector3f& a, const sf::Vector3f& b);
  static std::pair<double_t, double_t> vecToLatLon(const sf::Vector3f& v);
  bool rayIntersectsTriangle(const sf::Vector3f& dir, int32_t v0, int32_t v1, int32_t v2) const;
};

#endif
