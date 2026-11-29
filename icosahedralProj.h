#ifndef icosahedralProj_h_
#define icosahedralProj_h_

#include "projection.h"
#include "common.h"

#include <array>

#include <cmath>
#include <utility>
#include <algorithm>
#include <SFML/System/Vector2.hpp>
#include <SFML/System/Vector3.hpp>
#include <SFML/Graphics/VertexArray.hpp>

using Vector2d = sf::Vector2<double_t>;
using Vector3d = sf::Vector3<double_t>;

class icosahedralProj : public projection
{;
public:
  icosahedralProj(double_t, double_t, int32_t, int32_t);
  ~icosahedralProj();

  void setWindowSize(double_t, double_t) override;
  std::pair<double_t, double_t> getWindowSize() override;

  std::pair<double_t, double_t> convert(double_t, double_t) override;
  std::pair<double_t, double_t> convert(double_t, double_t, int32_t faceHint) override;

  // Convenience helper returning sf::Vector2f directly for SFML 3.0 drawing
  sf::Vector2f convertToVec2f(double_t lat, double_t lon) const;
  Vector2d convertToVec2d(double_t lat, double_t lon) const;
  
  std::vector<std::vector<sf::Vector2f>> projectPolygon(const std::vector<std::pair<double_t, double_t>>& latLonVerts, int32_t faceHint = -1) override;
  std::vector<std::pair<sf::Vector2f, sf::Vector2f>> projectSegment(std::pair<double_t, double_t> v0,std::pair<double_t, double_t> v1,int32_t faceHint = -1) override;

  std::vector<sf::VertexArray> getGradicule() override { return m_vecVA; }
  sf::VertexArray getGradiculeLine() override;


private:
    double_t m_width;
    double_t m_height;
       
    std::array<Vector3d, 12> m_vertices3D;                     // 12 icosahedron vertices on the unit sphere
    std::array<std::array<int, 3>, 20> m_faces;                // 20 triangular faces (indices into m_vertices3D)
    std::array<std::array<Vector2d, 3> ,20> m_unfoldedFaces2D; // 2D unfolded vertices for each face

    std::vector<std::pair<double_t, double_t>> m_mapCoords; // transformed grid points (y, x)
    std::vector<sf::VertexArray>               m_vecVA;     // cached graticule lines


    void initIcosahedron();
    void buildGradicule();

    // Projects (lat,lon) in radians and outputs which face index it landed on (for seam detection)
    Vector2d projectPoint(double_t latDeg, double_t lonDeg, int& outFaceIdx) const;
    Vector3d latLonToCartesian(double_t latDeg, double_t lonDeg) const;

    bool areFacesAdjacentIn2D(int32_t, int32_t) const;

    Vector2d projectCartesianOnFace(const Vector3d& P, int faceIdx) const;
    Vector3d findEdgeIntersection3D(const Vector3d& P0, const Vector3d& P1, int faceA) const;

    

    // SFML 3D vector math helpers
    static double_t dot(const Vector3d& a, const Vector3d& b);
    static Vector3d cross(const Vector3d& a, const Vector3d& b);
    static Vector3d normalize(const Vector3d& v);
};

#endif

