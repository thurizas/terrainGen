#ifndef _projection_h_
#define _projection_h_

//#include "gradicule.h"
#include "grid.h"

#include <string>
#include <vector>
#include <map>

#include <SFML/Graphics.hpp>

class projection
{
public:
  //projection(int32_t xs, int32_t ys, std::string s) : m_xdivs(xs), m_ydivs(ys), m_name(s), m_gradicule(gradicule(xs,ys)) { }
  projection(int32_t xs, int32_t ys, std::string s) : m_grid(Grid(xs, ys)), m_xdivs(xs), m_ydivs(ys),  m_name(s) {}
  virtual ~projection() { }

  virtual void setWindowSize(double_t, double_t) = 0;
  virtual std::pair<double_t, double_t> getWindowSize() = 0;

  virtual std::pair<double_t, double_t> convert(double_t, double_t) = 0;  // convert from(lat, long) -> (x,y)
  virtual std::pair<double_t, double_t> convert(double_t lat, double_t lon, int32_t faceHint)
  {
    return convert(lat, lon);
  }
  //virtual std::vector<sf::VertexArray> buildGradicule() = 0;
  virtual std::vector<sf::VertexArray> getGradicule() = 0;
  virtual sf::VertexArray getGradiculeLine() = 0;

  virtual std::vector<std::vector<sf::Vector2f>> projectPolygon(const std::vector<std::pair<double_t, double_t>>& latLonVerts, int32_t faceHint = -1)
  {
    std::vector<sf::Vector2f> poly;
    poly.reserve(latLonVerts.size());
    for (const auto& [lat, lon] : latLonVerts)
    {
      auto pt = convert(lat, lon, faceHint);
      poly.push_back({ static_cast<float_t>(pt.first), static_cast<float_t>(pt.second) });
    }
    return { poly };
  }

  // Projects a great-circle segment between two (lat, lon) points into 0, 1, or 2 screen segments.
  // Interrupted projections split segments that cross cut edges at the exact boundary.
  virtual std::vector<std::pair<sf::Vector2f, sf::Vector2f>> projectSegment(
    std::pair<double_t, double_t> v0, std::pair<double_t, double_t> v1, int32_t faceHint = -1)
  {
    auto p0 = convert(v0.first, v0.second, faceHint);
    auto p1 = convert(v1.first, v1.second, faceHint);
    return { {
      { static_cast<float_t>(p0.first), static_cast<float_t>(p0.second) },
      { static_cast<float_t>(p1.first), static_cast<float_t>(p1.second) }
    } };
  }

  std::string getName() { return m_name; }

  //gradicule   m_gradicule;
  Grid          m_grid;

private:
  int32_t                                        m_xdivs;
  int32_t                                        m_ydivs;
  std::string                                    m_name;              // name of projection
  std::vector <std::pair<double_t, double_t>>    m_points;            // lat,long coordinates
  std::vector<std::pair<double_t, double_t>>     m_cartPts;           // x,y coordinates for drawing maps
};

#endif
