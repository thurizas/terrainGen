// see https://en.wikipedia.org/wiki/Equal_Earth_projection for the conversions for latitude 
// and longitude to cartesian coordinates

#ifndef _equalearthproj_h_
#define _equalearthproj_h_

#include "projection.h"
#include "constants.h"
#include "logger.h"

class equalEarthProj : public projection
{
public:
  equalEarthProj(double_t winWidth, double_t winHeight, int32_t xs, int32_t ys);
  ~equalEarthProj();

  void setWindowSize(double_t, double_t);
  std::pair<double_t, double_t> getWindowSize();

  std::vector<sf::VertexArray> getGradicule() { return m_vecVA; }
  sf::VertexArray getGradiculeLine();

  std::pair<double_t, double_t> convert(double_t lat, double_t lon);

  

private:
  double_t     m_winWidth;
  double_t     m_winHeight;

  std::vector<std::pair<double_t, double_t>> m_mapCoords; // intersections points in x,y coordinates
  std::vector<sf::VertexArray>               m_vecVA;    // lines in gradicule
  
  sf::Vector2f forwardEqualEarth(double_t lat, double_t lon);
  void buildGradicule();
};

#endif

