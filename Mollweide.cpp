#include "Mollweide.h"
#include "constants.h" 

#include <iostream>

/* converts from latitude and longitude to x- and y- coordinates via the following 
 * equations:
 *
 *       R*2*sqrt(2)
 *  x = ------------ (l - l_0)cos(t)                   -2R*sqrt(2) <= x <= 2R*sqrt(2)
 *         PI
 *
 *   y = R*sqrt(2)*sin(t)                              -R*sqrt(2) <= y <= R*sqrt(2)
 *
 *   where 2*t + sin(2*t) = PI*sin(p)                  auxilliary equation.
 *
 * where l is the longitude, l_0 is the central meridian, p is the latitude and R is radius of the globe.
 * and t is an auxillary angle.
 *
 * The auxilliary equation can be solved by Newton-Raphson iteration.
 *
 *     if latitude is +/- pi/2  then t is +/- pi/2
 *
 *     else     t_0 = lat
 *              t_{n+1} = t_n - ((2*t_n + sin(2*t_n) - pi*sin(lat))/(2 + 2*cos(2*t_n)))
 *
 */
MollweideProj::MollweideProj(float_t w, float_t h, int32_t xs, int32_t ys/*, float r*/) : projection(xs, ys, "Mollweide"), m_winWidth(w), m_winHeigth(h), m_fRadius(170.0), m_fCoeff(170.0* sqrt(2.0))
{
  buildGradicule();
}


MollweideProj::~MollweideProj(void)
{
}

void MollweideProj::setWindowSize(double_t newWidth, double_t newHeight)
{
  m_winWidth = newWidth;
  m_winHeigth = newHeight;

  if (m_vecVA.size() > 0) m_vecVA.clear();
  buildGradicule();
}


std::pair<double_t, double_t> MollweideProj::getWindowSize()
{
  std::pair<double_t, double_t> ret = { m_winWidth, m_winHeigth };
  return ret;
}

/* precondition : expect lat and lon to be passed in as radians */
std::pair<double_t, double_t> MollweideProj::convert(double_t lat, double_t lon)
{
    double_t theta;                                                      // solution to auxillary equation....

    if((fabs(lat - PI/2) < EPSILON) || (fabs(PI/2 + lat) < EPSILON))     // latitude is \pm \pi/2 radians skip iteration and set theta to \pm \pi/2
    { 
        theta = lat;
    }
    else
    {
        
        theta = solveAux(lat, lat);              // iterate on auxillary equation
    }

    double_t x = 2*m_fCoeff * lon * cos(theta) / PI;
    double_t y = m_fCoeff * sin(theta);
   
    double_t cx = m_winWidth / 2.0f;
    double_t cy = m_winHeigth / 2.0f;
    //double_t renderScale = m_winWidth / 5.8; // 5.4f;

      //return sf::Vector2f(cx + x_proj * renderScale, cy - y_proj * renderScale);
     return std::pair<double_t, double_t>(cx + x ,cy - y);
 }


// solve with Newton-Raphson using iteration
double_t MollweideProj::solveAux(double_t lat_r, double_t guess)
{
    double_t newguess;

    newguess = guess - ((2*guess + sin(2*guess) - PI*sin(lat_r))/(2 + 2*cos(2*guess)));

    if(fabs(guess - newguess) <= 200* EPSILON)
    {
        return newguess;
    }
    else
        return solveAux(lat_r, newguess);
}

// for a non-interrupted projections, just read across the rows for latitude lines and down the columns of 
// longitude lines.
void MollweideProj::buildGradicule()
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
        auto [x, y] = projection::m_grid.getPt(ndx);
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

sf::VertexArray MollweideProj::getGradiculeLine()
{
  sf::VertexArray va = {};

  return va;
}




