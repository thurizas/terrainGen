#include "equalEarthProj.h"

equalEarthProj::equalEarthProj(double_t w, double_t h, int32_t xs, int32_t ys) : projection(xs,ys,"equal earth"), m_winWidth(w), m_winHeight(h)
{
  buildGradicule();
}

equalEarthProj::~equalEarthProj()
{

}

void equalEarthProj::setWindowSize(double_t newW, double_t newH)
{
  m_winWidth = newW;
  m_winHeight = newH;

  if (m_vecVA.size() > 0) m_vecVA.clear();
  buildGradicule();
}

std::pair<double_t, double_t> equalEarthProj::getWindowSize()
{
  std::pair<double_t, double_t> ret = { m_winWidth, m_winHeight };
  return ret;
}



std::pair<double_t, double_t> equalEarthProj::convert(double_t lat, double lon)
{
  std::pair<double_t, double_t> ret;
  sf::Vector2f pt = forwardEqualEarth(static_cast<float_t>(lat), static_cast<float_t>(lon));

  ret.first = static_cast<double_t>(pt.x);
  ret.second = static_cast<double_t>(pt.y);
  
  return ret;
}


/**************************************************************************************************
 * Function: 
 *
 * Abstract: The scaling factor of 5.4 in the calculation of renderScale is derived from the fact
 *           that in the standard equal earth projection width is [-2.67, 2.67] units, or 5.34 units
 *           using 5.4 allows for a slight border around the map in the sfRenderWindow.  see
 *           https://en.wikipedia.org/wiki/Equal_Earth_projection for a discussion of this projection
 *
 * Input   : lat - [in] the latitude of the point in radians, the range is [-pi/2, pi/2].  latitude
 *                      is represented by \phi in the wikipedia page.
 *           lon - [in] the longitude of the point in radians, the range is [-pi, pi].  longitude 
 *                      is represented by \lambda in the wikipedia page.
 * 
 *           The conversion from lat, lon coordinates to map X,Y coordinates are given by the 
 *           following equations:
 * 
 *           \sin(\theta) = \frac{\sqrt{3}}{2}\sin(\phi)                 (1) defines auxiliary eqn.
 *               \theta = asin(\frac{\sqrt{3}}{2}\sin(\phi)
 *           X = \frac{2\sqrt{3}\lambda\cos{\theta}}{9A_4\theta^8 + 7A_3\theta^6 + 3A_2\theta^2 + A_1}
 *           Y = \theta(A_4\theta^8 + A_3\theta^6 + A_2\theta^2 + A_1)
 * 
 *           where the constants are given by
 *           A_1 = 1.340264                  A_2 = -0.081106
 *           A_3 = 0.000893                  A_4 =  0.003796
 * 
 *           for reference the following points (lat,lon) transform in map coordinates (X, Y)
 *           world: ( 90, -180)       ( 75, -180)      ( 60, -180)        ( 45, -180)       ( 30, -180) 
 *           map  : (-1.3887, 1.3174) (-1.5113, 1.2535) (-2.7659, 1.0883) (-2.0089, 0.8602) (-2.1925,0.5929)
 * 
 *           world: ( 15, -180)       ( 0, -180)     (-15, -180)       (-30, -180)        (-45, -180) 
 *           map  : (-2.3058, 0.3020) (-2.3440, 0.0) (-2.3058, 0.3020) (-2.1925, -0.5929) (-2.0089, -0.8602)
 * 
 *           world: (-60, -180)        (-75, -180)       (-90, -180)
 *           map  : (-1.7659, -1.0883) (-1.5113,-1.2535) (-1.3887, -1.3174)
 *
 * Returns :
 *
 * Written : Nov 2026 (gkhuber) 
 *************************************************************************************************/
sf::Vector2f equalEarthProj::forwardEqualEarth(double_t lat, double_t lon)
{
  // 1. auxiliary parameter theta, \sin(\theta) = \frac{\sqrt(3)}{3}\sin(\phi}
  double_t theta = std::asin((sqrt3 / 2) * std::sin(lat));

  // 2. compute the powers of \theta in the polynominal equation
  double_t theta2 = theta * theta;
  double_t theta6 = theta2 * theta2 * theta2;
  double_t den = A1 + 3.0f * A2 * theta2 + 7.0f * A3 * theta6 + 9.0f * A4 * (theta6 * theta2);

  double_t x_proj = (2.0f * sqrt3 / 3.0f) * lon * std::cos(theta) / den;
  double_t y_proj = theta * (A1 + A2 * theta2 + A3 * theta6 + A4 * (theta6 * theta2));

  // map point coordinates to center of viewport
  double_t cx = m_winWidth / 2.0f;
  double_t cy = m_winHeight / 2.0f;

  double_t renderScale = m_winWidth / 5.8; // 5.4f;

  return sf::Vector2f(static_cast<float_t>(cx + x_proj * renderScale),
                      static_cast<float_t>(cy - y_proj * renderScale));
}


// for a non-interrupted projections, just read across the rows for latitude lines and down the columns of 
// longitude lines.
void equalEarthProj::buildGradicule()
{
  int32_t cntLatLines = projection::m_grid.getXDivs() + 1;
  int32_t cntLonLines = projection::m_grid.getYDivs();


  sf::Color  lineColor = sf::Color::Yellow;

  // (1) transform grid coordinates (lat, lon) into map coordinates

  std::vector<std::pair<double_t, double_t>> worldPts = projection::m_grid.getPts();

  for (auto [lat, lon] : worldPts)
  {
    std::pair<double_t, double_t> mapCoords = convert(lat, lon);
    m_mapCoords.push_back({ mapCoords.second, mapCoords.first });  // map coords are in form (y,x);
  }
  

  // (2) build map items to draw
  if (projection::m_grid.gridSize() > 0)
  {
    sf::VertexArray va(sf::PrimitiveType::LineStrip);

    // build horizontal lines
    for (int32_t row = 0; row < cntLatLines; row++)
    {
      sf::VertexArray va(sf::PrimitiveType::LineStrip);

      for (int32_t col = 0; col <= cntLonLines; col++)
      {
        int ndx = row * (cntLonLines + 1) + col;
        auto [x,y] = projection::m_grid.getPt(ndx);
        auto [x1, y1] = convert(x, y);
        va.append(sf::Vertex{ {static_cast<float_t>(x1), static_cast<float_t>(y1)}, lineColor });
      }
      m_vecVA.push_back(va);
    }

  // build vertical lines
    for (int32_t col = 0; col < cntLonLines + 1; col++)
    {
      sf::VertexArray va(sf::PrimitiveType::LineStrip);

      for (int32_t row = 0; row < cntLatLines; row++)
      {
        uint32_t ndx = col + row * (cntLonLines + 1);
        auto [x, y] = projection::m_grid.getPt(ndx);
        auto [x1, y1] = convert(x, y);
        va.append(sf::Vertex{ {static_cast<float_t>(x1), static_cast<float_t>(y1)}, lineColor });
      }

      m_vecVA.push_back(va);
    }
  }
}

sf::VertexArray equalEarthProj::getGradiculeLine()
{
  sf::VertexArray va = {};

  return va;
}