#include "icosahedralProj.h"
#include "constants.h"
#include "common.h"

#include <algorithm>
#include <limits>

//using Vector2d = sf::Vector2<double_t>;
//using Vector3d = sf::Vector3<double_t>;

icosahedralProj::icosahedralProj(double_t w, double_t h, int32_t xs, int32_t ys) : projection(xs, ys, "icosahedral"), m_width(w), m_height(h)
 {
    initIcosahedron();
    buildGradicule();
}

icosahedralProj::~icosahedralProj()
{  }

void icosahedralProj::setWindowSize(double_t width, double_t height) 
{
  m_width = width;
  m_height = height;
  buildGradicule();
}

std::pair<double_t, double_t> icosahedralProj::getWindowSize() {
    return { m_width, m_height };
}


/**********************************************************************************************************************
 * Function: initIcosahedron
 *
 * Abstract: Set up the initial verticies, faces and edges for an icosahedron inscribed in a unit-sphere with one vertex
 *           lying on the positive x axis and another lying on the negative x axis.  The unfolded icosahedron is given
 *           by:
 *               (0)
 *                /\      /\      /\      /\      /\             face 0    1-0-2     vertex 0 : (        0,        0,        1)
 *               /  \    /  \    /  \    /  \    /  \            face 1    2-0-3     vertex 1 : ( 0.894427,        0, 0.447214)
 *              / 0  \  /  1 \  /  2 \  / 3  \  / 4  \           face 2    3-0-4     vertex 2 : ( 0.276393, 0.850651, 0.447214)
 *             /      \/      \/      \/      \/      \          face 3    4-0-5     vertex 3 : (-0.723607, 0.525731, 0.447214)
 *           (1)     (2)     (3)     (4)     (5)     (1)         face 4    5-0-1     vertex 4 : (-0.723607,-0.525731, 0.447214)
 *           -------------------------------------------         face 5    6-1-2     vertex 5 : ( 0.276393,-0.850651, 0.447214)
 *             \      /\      /\      /\      /\      /\         face 6    7-2-3     vertex 6 : ( 0.723607, 0.525731,-0.447214)
 *              \ 5  /  \  6 /  \  7 /  \  8 /  \  9 /  \        face 7    8-3-4     vertex 7 : (-0.276393, 0.850651,-0.447214)
 *               \  / 10 \  / 11 \  / 12 \  / 13 \  / 14 \       face 8    9-4-5     vertex 8 : (-0.894427,        0,-0.447214)
 *                \/      \/      \/      \/      \/      \      face 9   10-5-1     vertex 9 : (-0.276393,-0.850651,-0.447214)
 *               (6)      (7)     (8)     (9)    (10)     (6)    face 10   6-2-7     vertex 10: ( 0.723607,-0.525731,-0.447214)
 *                 -----------------------------------------     face 11   7-3-8     vertex 11: (        0,        0,       -1)
 *                 \      /\      /\      /\      /\      /      face 12   8-4-9
 *                  \ 15 /  \ 16 /  \ 17 /  \ 18 /  \ 19 /       face 13   9-5-10    upper ring: k \in [0,1,2,3,4]
 *                   \  /    \  /    \  /    \  /    \  /        face 14  10-1-6     \frac{2}{sqrt{5}}\cos(\frac{2\pi k)}{5}), \frac{2}{sqrt{5}}\sin(\frac{2\pi k)}{5}),\frac{1}{sqrt{5}
 *                    \/      \/      \/      \/      \/         face 15  11-6-7
 *                   (11)                                        face 16  11-7-8     lower ring: k \in [0,1,2,3,4]
 *                                                               face 17  11-8-9     \frac{2}{sqrt{5}}\cos(\frac{2\pi k + \pi)}{5}), \frac{2}{sqrt{5}}\sin(\frac{2\pi k +\pi)}{5}),\frac{-1}{sqrt{5}
 *                                                               face 18  11-9-10
 *                                                               face 19  11-10-6
 *  
 * Input   : void
 *
 * Returns : void, but initialized the member variables m_vertices3D, m_faces and m_unfoldedFaces2D.
 *
 * Written : Nov 2026 (gkhuber)
 *********************************************************************************************************************/
void icosahedralProj::initIcosahedron() 
{
  // 1. Pole-aligned regular icosahedron vertices on the unit sphere
  const double_t latRing = std::atan(0.5);
  const double_t cosLat = std::cos(latRing);
  const double_t sinLat = std::sin(latRing);

  // Vertex 0: North Pole
  m_vertices3D[0] = { 0.0, 0.0, 1.0 };

  // Vertices 1..5: Upper ring at +26.565 deg
  for (int i = 0; i < 5; ++i) {
    double_t lon = (static_cast<double_t>(i) * 72.0) * DEG2RAD;
    m_vertices3D[1 + i] = {
        cosLat * std::cos(lon),
        cosLat * std::sin(lon),
        sinLat
    };
  }

  // Vertices 6..10: Lower ring at -26.565 deg (staggered by 36 deg)
  for (int i = 0; i < 5; ++i) {
    double_t lon = (36.0 + static_cast<double_t>(i) * 72.0) * DEG2RAD;
    m_vertices3D[6 + i] = {
        cosLat * std::cos(lon),
        cosLat * std::sin(lon),
        -sinLat
    };
  }

  // Vertex 11: South Pole
  m_vertices3D[11] = { 0.0, 0.0, -1.0 };

  // 2. Define the 20 equilateral faces (counter-clockwise outward winding)
  m_faces = { {
      // Top cap (5 triangles meeting at North Pole 0)
      {0, 1, 2}, {0, 2, 3}, {0, 3, 4}, {0, 4, 5}, {0, 5, 1},

      // Equatorial band (10 alternating triangles)
      {1, 6, 2}, {2, 6, 7}, {2, 7, 3}, {3, 7, 8}, {3, 8, 4},
      {4, 8, 9}, {4, 9, 5}, {5, 9, 10}, {5, 10, 1}, {1, 10, 6},

      // Bottom cap (5 triangles meeting at South Pole 11)
      {11, 7, 6}, {11, 8, 7}, {11, 9, 8}, {11, 10, 9}, {11, 6, 10}
  } };

  // 3. Symmetrical 2D unfolded net layout (x in [0.0, 5.5], y in [0.0, 3*h])
  const double_t h = sqrt3 / 2.0;

  auto setFace2D = [&](int faceIdx, Vector2d p0, Vector2d p1, Vector2d p2) {
    m_unfoldedFaces2D[faceIdx] = { p0, p1, p2 };
    };

  // Row 1: Top 5 North Pole triangles
  for (int i = 0; i < 5; ++i) {
    double_t xBase = static_cast<double_t>(i);
    setFace2D(i, { xBase + 0.5, 0.0 }, { xBase, h }, { xBase + 1.0, h });
  }

  // Row 2: 10 Equatorial triangles alternating down/up
  for (int i = 0; i < 5; ++i) {
    double_t xBase = static_cast<double_t>(i);
    setFace2D(5 + i * 2,
      { xBase, h },
      { xBase + 0.5, 2.0 * h },
      { xBase + 1.0, h }
    );
    setFace2D(5 + i * 2 + 1,
      { xBase + 1.0, h },
      { xBase + 0.5, 2.0 * h },
      { xBase + 1.5, 2.0 * h }
    );
  }

  // Row 3: Bottom 5 South Pole triangles
  for (int i = 0; i < 5; ++i) 
  {
    double_t xBase = 0.5 + static_cast<double_t>(i);
    setFace2D(15 + i, { xBase + 0.5, 3.0 * h },{ xBase + 1.0, 2.0 * h },{ xBase, 2.0 * h });
  }
}



bool icosahedralProj::areFacesAdjacentIn2D(int32_t faceA, int32_t faceB) const
{
  if (faceA == faceB) return true;
  if (faceA < 0 || faceA >= 20 || faceB < 0 || faceB >= 20) return false;

  // Two faces are connected on the 2D net if they share at least two 2D vertices (an edge)
  int sharedVertices = 0;
  const double_t tolSq = 1e-9;

  for (const auto& va : m_unfoldedFaces2D[faceA]) {
    for (const auto& vb : m_unfoldedFaces2D[faceB]) {
      double_t dx = va.x - vb.x;
      double_t dy = va.y - vb.y;
      if ((dx * dx + dy * dy) < tolSq) {
        ++sharedVertices;
      }
    }
  }
  return sharedVertices >= 2;
}


void icosahedralProj::buildGradicule()
{
  m_mapCoords.clear();
  m_vecVA.clear();

  int32_t cntLatLines = projection::m_grid.getXDivs() + 1;
  int32_t cntLonLines = projection::m_grid.getYDivs();

  sf::Color lineColor = sf::Color::Yellow;
  
  auto toSfVec2f = [](const Vector2d& v) -> sf::Vector2f {
    return { static_cast<float_t>(v.x), static_cast<float_t>(v.y) };
    };
  auto appendSample = [&](sf::VertexArray& va, int& prevFace, Vector3d& prevP3D, double_t lat, double_t lon)
    {
      int faceIdx = -1;
      Vector3d currP3D = latLonToCartesian(lat, lon);
      Vector2d pt = projectPoint(lat, lon, faceIdx);

      if (prevFace != -1 && !areFacesAdjacentIn2D(prevFace, faceIdx))
      {
        // Find exact 3D crossing on the shared icosahedron edge
        Vector3d edgeHit3D = findEdgeIntersection3D(prevP3D, currP3D, prevFace);

        // 1. Terminate the outgoing line strip right on prevFace's border
        Vector2d exitPt2D = projectCartesianOnFace(edgeHit3D, prevFace);
        va.append(sf::Vertex{ toSfVec2f(exitPt2D), lineColor });
        if (va.getVertexCount() > 1) {
          m_vecVA.push_back(va);
        }
        va.clear();

        // 2. Start the incoming line strip right on faceIdx's border
        Vector2d entryPt2D = projectCartesianOnFace(edgeHit3D, faceIdx);
        va.append(sf::Vertex{ toSfVec2f(entryPt2D), lineColor });
      }

      va.append(sf::Vertex{ toSfVec2f(pt), lineColor });
      prevFace = faceIdx;
      prevP3D = currP3D;
    };

  // (1) Transform grid coordinates (lat, lon in radians) into map coordinates
  const auto& worldPts = projection::m_grid.getPts();
  m_mapCoords.reserve(worldPts.size());
  for (const auto& [lat, lon] : worldPts) {
    std::pair<double_t, double_t> mapCoords = convert(lat, lon);
    m_mapCoords.push_back({ mapCoords.second, mapCoords.first }); 
  }

  // (2) Build horizontal (latitude) and vertical (longitude) graticule lines
  if (projection::m_grid.gridSize() > 0) {
    // Subdivide grid intervals for smooth curves across spherical faces
    const int subSteps = 8;

    // Horizontal (latitude) lines
    for (int32_t row = 0; row < cntLatLines; ++row) 
    {
      sf::VertexArray va(sf::PrimitiveType::LineStrip);
      int prevFace = -1;
      Vector3d prevP3D{ 0.0, 0.0, 0.0 };

      for (int32_t col = 0; col < cntLonLines; ++col) {
        int ndx0 = row * (cntLonLines + 1) + col;
        int ndx1 = row * (cntLonLines + 1) + (col + 1);
        auto [lat0, lon0] = projection::m_grid.getPt(ndx0);
        auto [lat1, lon1] = projection::m_grid.getPt(ndx1);

        int steps = (col == cntLonLines - 1) ? subSteps : subSteps - 1;
        for (int s = 0; s <= steps; ++s) {
          double_t alpha = static_cast<double_t>(s) / static_cast<double_t>(subSteps);
          appendSample(va, prevFace, prevP3D,
            lat0 + (lat1 - lat0) * alpha,
            lon0 + (lon1 - lon0) * alpha);
        }
      }
      if (va.getVertexCount() > 1) m_vecVA.push_back(va);
    }

    // Vertical (longitude) lines
    for (int32_t col = 0; col <= cntLonLines; ++col)
    {
      sf::VertexArray va(sf::PrimitiveType::LineStrip);
      int prevFace = -1;
      Vector3d prevP3D{ 0.0, 0.0, 0.0 };

      for (int32_t row = 0; row < cntLatLines - 1; ++row) {
        int ndx0 = col + row * (cntLonLines + 1);
        int ndx1 = col + (row + 1) * (cntLonLines + 1);
        auto [lat0, lon0] = projection::m_grid.getPt(ndx0);
        auto [lat1, lon1] = projection::m_grid.getPt(ndx1);

        int steps = (row == cntLatLines - 2) ? subSteps : subSteps - 1;
        for (int s = 0; s <= steps; ++s) {
          double_t alpha = static_cast<double_t>(s) / static_cast<double_t>(subSteps);
          appendSample(va, prevFace, prevP3D,
            lat0 + (lat1 - lat0) * alpha,
            lon0 + (lon1 - lon0) * alpha);
        }
      }
      if (va.getVertexCount() > 1) m_vecVA.push_back(va);
    }
  }
}



sf::VertexArray icosahedralProj::getGradiculeLine() 
{
  sf::VertexArray borders(sf::PrimitiveType::Lines);
  const sf::Color borderColor(200, 200, 200, 200);

  const double_t netMinX = 0.0;
  const double_t netWidth = 5.5;
  const double_t netHeight = 3.0 * (sqrt3 / 2.0);
  double_t scale = std::min(m_width / netWidth, m_height / netHeight) * 0.95;
  double_t offsetX = (m_width - netWidth * scale) * 0.5;
  double_t offsetY = (m_height - netHeight * scale) * 0.5;

  for (const auto& tri : m_unfoldedFaces2D) {
    for (int e = 0; e < 3; ++e) {
      const Vector2d& p1 = tri[e];
      const Vector2d& p2 = tri[(e + 1) % 3];

      sf::Vector2f v1{
          static_cast<float_t>(offsetX + (p1.x - netMinX) * scale),
          static_cast<float_t>(offsetY + p1.y * scale)
      };
      sf::Vector2f v2{
          static_cast<float_t>(offsetX + (p2.x - netMinX) * scale),
          static_cast<float_t>(offsetY + p2.y * scale)
      };

      borders.append(sf::Vertex{ v1, borderColor });
      borders.append(sf::Vertex{ v2, borderColor });
    }
  }
  return borders;
}



Vector2d icosahedralProj::projectPoint(double_t lat, double_t lon, int& outFaceIdx) const
{
  Vector3d P = latLonToCartesian(lat, lon);

  int bestFace = 0;
  double_t bestMinBary = -std::numeric_limits<double_t>::infinity();

  for (int i = 0; i < 20; ++i) {
    const Vector3d& A = m_vertices3D[m_faces[i][0]];
    const Vector3d& B = m_vertices3D[m_faces[i][1]];
    const Vector3d& C = m_vertices3D[m_faces[i][2]];

    Vector3d normal = cross(B - A, C - A);
    double_t denom = dot(normal, P);
    if (denom <= 1e-12) continue;

    double_t t = dot(normal, A) / denom;
    Vector3d P_plane = P * t;

    Vector3d v0 = B - A;
    Vector3d v1 = C - A;
    Vector3d v2 = P_plane - A;

    double_t d00 = dot(v0, v0);
    double_t d01 = dot(v0, v1);
    double_t d11 = dot(v1, v1);
    double_t d20 = dot(v2, v0);
    double_t d21 = dot(v2, v1);

    double_t invDenom = 1.0 / (d00 * d11 - d01 * d01);
    double_t v = (d11 * d20 - d01 * d21) * invDenom;
    double_t w = (d00 * d21 - d01 * d20) * invDenom;
    double_t u = 1.0 - v - w;

    double_t minBary = std::min({ u, v, w });
    if (minBary > bestMinBary) {
      bestMinBary = minBary;
      bestFace = i;
    }
  }

  outFaceIdx = bestFace;
  return projectCartesianOnFace(P, bestFace);
}



Vector2d icosahedralProj::convertToVec2d(double_t lat, double_t lon) const 
{
    int dummyFace = 0;
    return projectPoint(lat, lon, dummyFace);
}

sf::Vector2f icosahedralProj::convertToVec2f(double_t lat, double_t lon) const 
{
    Vector2d pt = convertToVec2d(lat, lon);
    return { static_cast<float>(pt.x), static_cast<float>(pt.y) };
}

std::pair<double_t, double_t> icosahedralProj::convert(double_t lat, double_t lon) 
{
    Vector2d pos = convertToVec2d(lat, lon);
    return { pos.x, pos.y };
}

std::pair<double_t, double_t> icosahedralProj::convert(double_t lat, double_t lon, int32_t faceHint)
{
  if (faceHint >= 0 && faceHint < 20)
  {
    Vector3d P = latLonToCartesian(lat, lon);
    Vector2d pos = projectCartesianOnFace(P, faceHint);
    return { pos.x, pos.y };
  }
  return convert(lat, lon);
}




// helper functions
/**********************************************************************************************************************
 * Function: latlonToCartesian
 *
 * Abstract: converts a coordinate in (lat, lon) to 3D-cartesian coordinates (x,y,z)
 *
 * Input   : lat -- [in] the latitude of the point in radians
 *           lon -- [in] the longitude of the point in radians
 *
 * Returns : a Vector3 object with the x,y, and z coordinates
 *
 * Written : Nov 2026 (gkhuber)
 *********************************************************************************************************************/
Vector3d icosahedralProj::latLonToCartesian(double_t lat, double_t lon) const
{
    return {std::cos(lat) * std::cos(lon),  std::cos(lat) * std::sin(lon), std::sin(lat) };
}


Vector2d icosahedralProj::projectCartesianOnFace(const Vector3d& P, int faceIdx) const
{
  const Vector3d& A = m_vertices3D[m_faces[faceIdx][0]];
  const Vector3d& B = m_vertices3D[m_faces[faceIdx][1]];
  const Vector3d& C = m_vertices3D[m_faces[faceIdx][2]];

  Vector3d normal = cross(B - A, C - A);
  double_t denom = dot(normal, P);
  double_t t = (std::abs(denom) > 1e-12) ? (dot(normal, A) / denom) : 1.0;
  Vector3d P_plane = P * t;

  Vector3d v0 = B - A;
  Vector3d v1 = C - A;
  Vector3d v2 = P_plane - A;

  double_t d00 = dot(v0, v0);
  double_t d01 = dot(v0, v1);
  double_t d11 = dot(v1, v1);
  double_t d20 = dot(v2, v0);
  double_t d21 = dot(v2, v1);

  double_t invDenom = 1.0 / (d00 * d11 - d01 * d01);
  double_t v = (d11 * d20 - d01 * d21) * invDenom;
  double_t w = (d00 * d21 - d01 * d20) * invDenom;
  double_t u = 1.0 - v - w;

  // Clamp tiny floating-point overshoot so vertices stay strictly on the triangle edge
  u = std::clamp(u, 0.0, 1.0);
  v = std::clamp(v, 0.0, 1.0);
  w = std::clamp(w, 0.0, 1.0);
  double_t sum = u + v + w;
  if (sum > 0.0) {
    u /= sum;
    v /= sum;
    w /= sum;
  }

  const auto& tri2D = m_unfoldedFaces2D[faceIdx];
  Vector2d normPos = tri2D[0] * u + tri2D[1] * v + tri2D[2] * w;

  const double_t netMinX = 0.0;
  const double_t netWidth = 5.5;
  const double_t netHeight = 3.0 * (sqrt3 / 2.0);

  double_t scale = std::min(m_width / netWidth, m_height / netHeight) * 0.95;
  double_t offsetX = (m_width - netWidth * scale) * 0.5;
  double_t offsetY = (m_height - netHeight * scale) * 0.5;

  return {
      offsetX + (normPos.x - netMinX) * scale,
      offsetY + normPos.y * scale
  };
}

// find the point of the great circle P_0 to P_1 that intersects with a face edge.
Vector3d icosahedralProj::findEdgeIntersection3D(const Vector3d& P0, const Vector3d& P1, int faceA) const
{
  Vector3d arcNormal = cross(P0, P1);
  if (dot(arcNormal, arcNormal) <= 1e-24) {
    return P0;
  }

  Vector3d midpoint = P0 + P1;
  Vector3d bestHit = P0;
  double_t bestEdgeScore = -std::numeric_limits<double_t>::infinity();

  // Test each of the 3 edges of faceA to find which edge the arc P0->P1 exits through
  for (int e = 0; e < 3; ++e) {
    const Vector3d& V1 = m_vertices3D[m_faces[faceA][e]];
    const Vector3d& V2 = m_vertices3D[m_faces[faceA][(e + 1) % 3]];

    Vector3d edgeNormal = cross(V1, V2);
    Vector3d lineDir = cross(edgeNormal, arcNormal);
    double_t lenSq = dot(lineDir, lineDir);
    if (lenSq <= 1e-24) continue;

    Vector3d candidate = lineDir * (1.0 / std::sqrt(lenSq));
    if (dot(candidate, midpoint) < 0.0) {
      candidate = candidate * -1.0;
    }

    // Check that candidate lies between P0 and P1 on the sphere
    // and lies on the segment V1->V2 (maximizing dot with V1+V2 when inside edge span)
    double_t spanCheck = dot(cross(P0, candidate), arcNormal) * dot(cross(candidate, P1), arcNormal);
    double_t edgeSpan = dot(cross(V1, candidate), edgeNormal) * dot(cross(candidate, V2), edgeNormal);

    if (spanCheck >= -1e-9 && edgeSpan >= -1e-9) {
      double_t score = dot(candidate, midpoint);
      if (score > bestEdgeScore) {
        bestEdgeScore = score;
        bestHit = candidate;
      }
    }
  }

  return bestHit;
}


/**********************************************************************************************************************
 * Function: dot
 *
 * Abstract: calculates the dot product of two sfml-vectors.  uses the standard formula 
 *           a \cdot b = \sum_{i=0}^3 a_ib_i     
 *
 * Input   : a -- [in] sfml::vector3f object representing the first vector
 *           b -- [in] sfml::vector3f object representing the second vector
 *
 * Returns : a double_t_t value with the dot product of the two vectors
 *
 * Written : Nov 2026 (gkhuber)
 *********************************************************************************************************************/
double_t icosahedralProj::dot(const Vector3d& a, const Vector3d& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}


/**********************************************************************************************************************
 * Function: cross
 *
 * Abstract: calculates the cross product of two sfml-vectors.  uses the standard formula
 *                       |  i    j    k  |
 *           a \time b = | a_x  a_y  a_z | = (a_y*b_z - a_z*b_y)i - (a.x*b_z - a.z*b.x)j + (a.x*b.y - a.y*b.z)k
 *                       | b_x  b_y  b_z |
 * 
 * Input   : a -- [in] sfml::vector3f object representing the first vector
 *           b -- [in] sfml::vector3f object representing the second vector
 *
 * Returns : a double_t_t value with the dot product of the two vectors
 *
 * Written : Nov 2026 (gkhuber)
 *********************************************************************************************************************/
Vector3d icosahedralProj::cross(const Vector3d& a, const Vector3d& b) {
    return { a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x };
}


Vector3d icosahedralProj::normalize(const Vector3d& v)
{
  double_t len = std::sqrt(v.x * v.x + v.y * v.y * v.z * v.z);
  if (len < 1e-15) return { 0.0, 0.0, 0.0 };
  else return { v.x / len, v.y / len, v.z / len };
}






