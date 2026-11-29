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
  projection(int32_t xs, int32_t ys, std::string s) : m_xdivs(xs), m_ydivs(ys), m_name(s), m_grid(Grid(xs, ys)) {}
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
