#include "grid.h"
#include "constants.h"


Grid::Grid(int32_t slices, int32_t segments) : m_slices(slices), m_segments(segments)
{
  buildGrid();
}

Grid::~Grid()
{  }

std::pair<double_t, double_t> Grid::getPt(int32_t ndx)
{
  std::pair<double_t, double_t> ret = {};

  if ((ndx >= 0) && (ndx < m_pts.size()))
  {
    ret = m_pts.at(ndx);
  }


  return ret;
}

void Grid::buildGrid()
{
  double_t deltaLat = static_cast<double_t>(180.0 / m_slices);
  double_t deltaLon = static_cast<double_t>(360.0 / m_segments);

  for (double_t lat = 90.0; lat >= -90.0; lat -= deltaLat)
  {
    for (double_t lon = -180; lon <= 180; lon += deltaLon)
    {
      m_pts.push_back(std::pair<double_t, double_t>(lat*DEG2RAD, lon*DEG2RAD));  // world points are in form (lat, lon)
    }
  }
}