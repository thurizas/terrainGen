/*
This generates an icosahedron sub-division tessellation of the sphere.  In this method, each of the three sides of a face is
divided in half and the resulting six nodes are use to create four new sub-faces.  The number of verticies, faces and edges 
are shown in the following table:

subdivision      vertices        faces          edges  side-length (km)  flat area (km^2)
  0                  12            20             30      6,308.77          17,234,174
  1                  42            80            120      3,279.20           4,656.247
  2                 162           320            480      1,655.43           1,186,645
  3                 642         1,280          1,920        829.70             298,086
  4               2,562         5,120          7,680        415.10              74,611
  5              10,242        20,480         30,720        207.58              18,658
  6              40,962        81,920        122,880        103.79               4,665
  7             163,842       327,680        491,520         51.90               1,166
  8             655,362     1,310,720      1,966,080         25.95                 291.6
  9           2,621,442     5,242,880      7,864,320         12.97                  72.89
 10          10,485,762    20,971,520     31,457,280          6.79                  18.22

 The number of vertices is given by: 10*4^n + 2 and the number of faces is given by: 20*4^n.  The number of edges is 
 given from Eulers formula, V - E + F = 2.
 
 The length and area columns are based on a circumscribed circle of radius 6000km (N.B. The Earth's radius is approximately
 6371 km).
 
 In the method, the number of sub-divisions is clamped to the interval [0, 8]
 */

#include "icosaTess.h"

icosaTess::icosaTess(int32_t subDivisions) : m_subdivisions(std::clamp(subDivisions, 0, 8))
{
  buildMesh();
  buildAdjacency();
}

icosaTess::~icosaTess()
{

}


void icosaTess::buildMesh()
{
  m_vertices.clear();
  m_nodes.clear();
  m_leafFaces.clear();

  // 1. Construct base pole-aligned unit icosahedron (12 vertices, 20 faces)
  const float_t latRing = std::atan(0.5f);
  const float_t cosLat = std::cos(latRing);
  const float_t sinLat = std::sin(latRing);

  m_vertices.push_back({ 0.0f, 0.0f, 1.0f }); // 0: North Pole

  for (int i = 0; i < 5; ++i)
  {
    float_t lon = static_cast<float_t>((i * 72.0) * DEG2RAD);
    m_vertices.push_back({ cosLat * std::cos(lon), cosLat * std::sin(lon), sinLat });
  }

  for (int i = 0; i < 5; ++i)
  {
    float_t lon = static_cast<float_t>((36.0 + i * 72.0) * DEG2RAD);
    m_vertices.push_back({ cosLat * std::cos(lon), cosLat * std::sin(lon), -sinLat });
  }

  m_vertices.push_back({ 0.0f, 0.0f, -1.0f }); // 11: South Pole

  const int32_t baseFaces[20][3] = {
    {0, 1, 2}, {0, 2, 3}, {0, 3, 4}, {0, 4, 5}, {0, 5, 1},
    {1, 6, 2}, {2, 6, 7}, {2, 7, 3}, {3, 7, 8}, {3, 8, 4},
    {4, 8, 9}, {4, 9, 5}, {5, 9, 10}, {5, 10, 1}, {1, 10, 6},
    {11, 7, 6}, {11, 8, 7}, {11, 9, 8}, {11, 10, 9}, {11, 6, 10}
  };

  // Root nodes 0..19
  for (int i = 0; i < 20; ++i)
  {
    TriNode root;
    root.v = { baseFaces[i][0], baseFaces[i][1], baseFaces[i][2] };
    root.children = { -1, -1, -1, -1 };
    root.baseFace = i;
    m_nodes.push_back(root);
  }

  // Edge midpoint cache so shared edges produce identical vertex indices
  std::unordered_map<uint64_t, int32_t> midpointCache;
  auto getMidpoint = [&](int32_t a, int32_t b) -> int32_t {
    uint64_t lo = static_cast<uint64_t>(std::min(a, b));
    uint64_t hi = static_cast<uint64_t>(std::max(a, b));
    uint64_t key = (lo << 32) | hi;

    auto it = midpointCache.find(key);
    if (it != midpointCache.end()) return it->second;

    sf::Vector3f mid = normalize((m_vertices[a] + m_vertices[b]) * 0.5f);
    int32_t idx = static_cast<int32_t>(m_vertices.size());
    m_vertices.push_back(mid);
    midpointCache[key] = idx;
    return idx;
    };

  // 2. Iteratively subdivide level by level
  std::vector<int32_t> currentLevel(20);
  for (int32_t i = 0; i < 20; ++i) currentLevel[i] = i;

  for (int32_t level = 0; level < m_subdivisions; ++level)
  {
    std::vector<int32_t> nextLevel;
    nextLevel.reserve(currentLevel.size() * 4);

    for (int32_t nodeIdx : currentLevel)
    {
      int32_t v0 = m_nodes[nodeIdx].v[0];
      int32_t v1 = m_nodes[nodeIdx].v[1];
      int32_t v2 = m_nodes[nodeIdx].v[2];

      int32_t m01 = getMidpoint(v0, v1);
      int32_t m12 = getMidpoint(v1, v2);
      int32_t m20 = getMidpoint(v2, v0);

      std::array<std::array<int32_t, 3>, 4> subTris = { {
        { v0, m01, m20 },
        { m01, v1, m12 },
        { m20, m12, v2 },
        { m01, m12, m20 }
      } };

      for (int c = 0; c < 4; ++c)
      {
        int32_t childIdx = static_cast<int32_t>(m_nodes.size());
        TriNode child;
        child.v = subTris[c];
        child.children = { -1, -1, -1, -1 };
        child.baseFace = m_nodes[nodeIdx].baseFace;
        m_nodes.push_back(child);

        m_nodes[nodeIdx].children[c] = childIdx;
        nextLevel.push_back(childIdx);
      }
    }
    currentLevel = std::move(nextLevel);
  }

  // 3. Populate leaf faces with precomputed centroids & antimeridian-unwrapped (lat, lon)
  m_leafFaces.reserve(currentLevel.size());
  for (int32_t nodeIdx : currentLevel)
  {
    int32_t leafIdx = static_cast<int32_t>(m_leafFaces.size());
    m_nodes[nodeIdx].leafIdx = leafIdx;

    LeafFace leaf;
    leaf.v = m_nodes[nodeIdx].v;
    leaf.neighbors = { -1, -1, -1 };
    leaf.centroid = normalize(m_vertices[leaf.v[0]] + m_vertices[leaf.v[1]] + m_vertices[leaf.v[2]]);

    for (int k = 0; k < 3; ++k)
    {
      leaf.latLonVerts[k] = vecToLatLon(m_vertices[leaf.v[k]]);
    }

    // Unwrap vertices crossing the +/- PI antimeridian so 2D polygons stay local
    //double_t refLon = leaf.latLonVerts[0].second;
    // for (int k = 1; k < 3; ++k)
    // {
    //   double_t& lon = leaf.latLonVerts[k].second;
    //   if (lon - refLon > PI)       lon -= 2.0 * PI;
    //   else if (refLon - lon > PI)  lon += 2.0 * PI;
    // }
    double_t refLon = vecToLatLon(leaf.centroid).second;
    for (int k = 0; k < 3; ++k)
    {
      leaf.latLonVerts[k] = vecToLatLon(m_vertices[leaf.v[k]]);
      double_t& lon = leaf.latLonVerts[k].second;
      if (lon - refLon > PI)       lon -= 2.0 * PI;
      else if (refLon - lon > PI)  lon += 2.0 * PI;
    }
    leaf.baseFace = m_nodes[nodeIdx].baseFace;
    m_leafFaces.push_back(leaf);
  }
}

void icosaTess::buildAdjacency()
{
  // Map undirected edge (minV, maxV) -> (firstLeafIdx, localEdgeSlot)
  struct EdgeRef { int32_t faceIdx; int32_t edgeSlot; };
  std::unordered_map<uint64_t, EdgeRef> edgeMap;
  edgeMap.reserve(m_leafFaces.size() * 2);

  for (int32_t f = 0; f < static_cast<int32_t>(m_leafFaces.size()); ++f)
  {
    for (int e = 0; e < 3; ++e)
    {
      int32_t a = m_leafFaces[f].v[e];
      int32_t b = m_leafFaces[f].v[(e + 1) % 3];
      uint64_t key = (static_cast<uint64_t>(std::min(a, b)) << 32) | static_cast<uint64_t>(std::max(a, b));

      auto it = edgeMap.find(key);
      if (it == edgeMap.end())
      {
        edgeMap[key] = { f, e };
      }
      else
      {
        int32_t otherFace = it->second.faceIdx;
        int32_t otherSlot = it->second.edgeSlot;
        m_leafFaces[f].neighbors[e] = otherFace;
        m_leafFaces[otherFace].neighbors[otherSlot] = f;
      }
    }
  }
}

void icosaTess::initCells(std::vector<cell>& grid) const
{
  grid.resize(m_leafFaces.size());
  for (size_t i = 0; i < m_leafFaces.size(); ++i)
  {
    grid[i].pos = m_leafFaces[i].centroid;
    auto [lat, lon] = vecToLatLon(m_leafFaces[i].centroid);
    grid[i].lat = static_cast<float_t>(lat);
    grid[i].lon = static_cast<float_t>(lon);
  }
}


bool icosaTess::rayIntersectsTriangle(const sf::Vector3f& dir, int32_t v0, int32_t v1, int32_t v2) const
{
  const sf::Vector3f& A = m_vertices[v0];
  const sf::Vector3f& B = m_vertices[v1];
  const sf::Vector3f& C = m_vertices[v2];

  // Spherical triangle containment via triple scalar products (with small epsilon for edge hits)
  const float_t eps = -1e-6f;
  float_t d0 = dot(cross(A, B), dir);
  float_t d1 = dot(cross(B, C), dir);
  float_t d2 = dot(cross(C, A), dir);

  return (d0 >= eps && d1 >= eps && d2 >= eps);
}

int32_t icosaTess::vecToCellIndex(const sf::Vector3f& v) const
{
  sf::Vector3f dir = normalize(v);

  // 1. Find containing base icosahedral face (0..19)
  int32_t currNode = 0;
  float_t bestDot = -2.0f;

  for (int32_t i = 0; i < 20; ++i)
  {
    if (rayIntersectsTriangle(dir, m_nodes[i].v[0], m_nodes[i].v[1], m_nodes[i].v[2]))
    {
      currNode = i;
      break;
    }
    sf::Vector3f c = normalize(m_vertices[m_nodes[i].v[0]] + m_vertices[m_nodes[i].v[1]] + m_vertices[m_nodes[i].v[2]]);
    float_t d = dot(dir, c);
    if (d > bestDot)
    {
      bestDot = d;
      currNode = i;
    }
  }

  // 2. Traverse down the 4-way subdivision tree
  while (m_nodes[currNode].children[0] != -1)
  {
    int32_t nextNode = m_nodes[currNode].children[0];
    float_t bestChildDot = -2.0f;

    for (int c = 0; c < 4; ++c)
    {
      int32_t childIdx = m_nodes[currNode].children[c];
      const auto& cv = m_nodes[childIdx].v;
      if (rayIntersectsTriangle(dir, cv[0], cv[1], cv[2]))
      {
        nextNode = childIdx;
        break;
      }
      sf::Vector3f center = normalize(m_vertices[cv[0]] + m_vertices[cv[1]] + m_vertices[cv[2]]);
      float_t d = dot(dir, center);
      if (d > bestChildDot)
      {
        bestChildDot = d;
        nextNode = childIdx;
      }
    }
    currNode = nextNode;
  }

  return m_nodes[currNode].leafIdx;
}



float_t icosaTess::sampleElevation(const std::vector<cell>& grid, const sf::Vector3f& v) const
{
  int32_t idx = vecToCellIndex(v);
  if (idx < 0 || idx >= static_cast<int32_t>(m_leafFaces.size()))
    return 0.0f;

  // Inverse-distance weighted interpolation across the containing triangle and its 3 edge neighbors
  sf::Vector3f dir = normalize(v);
  float_t totalWeight = 0.0f;
  float_t weightedElev = 0.0f;

  auto accumulate = [&](int32_t faceIdx) {
    if (faceIdx < 0 || faceIdx >= static_cast<int32_t>(grid.size())) return;
    sf::Vector3f diff = dir - m_leafFaces[faceIdx].centroid;
    float_t distSq = dot(diff, diff);
    float_t w = 1.0f / (distSq + 1e-6f);
    weightedElev += grid[faceIdx].elevation * w;
    totalWeight += w;
    };

  accumulate(idx);
  for (int32_t nIdx : m_leafFaces[idx].neighbors)
  {
    accumulate(nIdx);
  }

  return (totalWeight > 0.0f) ? (weightedElev / totalWeight) : grid[idx].elevation;
}



std::span<const int32_t> icosaTess::getNeighbors(int32_t cellIdx) const
{
  if (cellIdx < 0 || cellIdx >= static_cast<int32_t>(m_leafFaces.size()))
    return {};
  return m_leafFaces[cellIdx].neighbors;
}

int32_t icosaTess::getCellFaceHint(int32_t cellIdx) const
{
  if (cellIdx < 0 || cellIdx >= static_cast<int32_t>(m_leafFaces.size()))
    return -1;
  return m_leafFaces[cellIdx].baseFace;
}

void icosaTess::getCellPolygon(int32_t cellIdx, std::vector<std::pair<double_t, double_t>>& outVertices) const
{
  outVertices.clear();
  if (cellIdx < 0 || cellIdx >= static_cast<int32_t>(m_leafFaces.size()))
    return;

  outVertices.assign(m_leafFaces[cellIdx].latLonVerts.begin(), m_leafFaces[cellIdx].latLonVerts.end());
}

void icosaTess::getCellUniqueEdges(int32_t cellIdx, std::vector<cellEdge>& outEdges) const
{
  outEdges.clear();
  if (cellIdx < 0 || cellIdx >= static_cast<int32_t>(m_leafFaces.size()))
    return;

  const auto& leaf = m_leafFaces[cellIdx];
  for (int e = 0; e < 3; ++e)
  {
    int32_t nIdx = leaf.neighbors[e];
    if (nIdx > cellIdx) // Emit each shared edge once
    {
      outEdges.push_back({ nIdx, leaf.latLonVerts[e], leaf.latLonVerts[(e + 1) % 3] });
    }
  }
}

void icosaTess::buildGlobeMesh(std::vector<globeVertex>& outVertices, std::vector<uint32_t>& outIndices) const
{
  outVertices.clear();
  outIndices.clear();
  outVertices.reserve(m_leafFaces.size() * 3);
  outIndices.reserve(m_leafFaces.size() * 3);

  for (int32_t f = 0; f < static_cast<int32_t>(m_leafFaces.size()); ++f)
  {
    uint32_t base = static_cast<uint32_t>(outVertices.size());
    for (int k = 0; k < 3; ++k)
    {
      outVertices.push_back({ m_vertices[m_leafFaces[f].v[k]], f });
      outIndices.push_back(base + k);
    }
  }
}








///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// helper functions
sf::Vector3f icosaTess::normalize(const sf::Vector3f& v)
{
  float_t len = std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
  if (len <= 1E-12) return { 0.0f, 0.0f, 1.0f };
  return { v.x / len, v.y / len, v.z / len };
}

float_t icosaTess::dot(const sf::Vector3f& a, const sf::Vector3f& b)
{
  return a.x * b.x + a.y * b.y + a.z * b.z;
}

sf::Vector3f icosaTess::cross(const sf::Vector3f& a, const sf::Vector3f& b)
{
  return { a.y * b.z - a.z * b.y, -(a.x * b.z - a.z * b.x), a.x * b.y - a.y * b.x };
}

point2d icosaTess::vecToLatLon(const sf::Vector3f& v)
{
  double_t lat = std::asin(std::clamp(static_cast<double_t>(v.z), -1.0, 1.0));
  double_t lon = std::atan2(static_cast<double_t>(v.y), static_cast<double_t>(v.x));
  return { lat, lon };
}
