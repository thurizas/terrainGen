#ifndef _grid_h_
#define _grid_h_

#include <cstdint>
#include <cmath>

#include <vector>
#include <map>

// This class set up a grid of lat,lon points.
//
// parameters - slices  :   number of horizontal slices (latitude)
//            - segments:   number of verticle slices (longitude)
// 
// creates and array of (slices+1)*(segments+1) elements of type 
// std::pair<float_t, float_t>(lon, lat).
//
// for example, 7 slices and 7 segments would produce:
// ( 90, -180),( 90, -120),( 90, -60),( 90, 0),( 90, 60),( 90, 120),( 90, 180)
// ( 60, -180),( 60, -120),( 60, -60),( 60, 0),( 60, 60),( 60, 120),( 60, 180)
// ( 30, -180),( 30, -120),( 30, -60),( 30, 0),( 30, 60),( 30, 120),( 30, 180)
// (  0, -180),(  0, -120),(  0, -60),(  0, 0),(  0, 60),(  0, 120),(  0, 180)
// (-30, -180),(-30, -120),(-30, -60),(-30, 0),(-30, 60),(-30, 120),(-30, 180)
// (-60, -180),(-60, -120),(-60, -60),(-60, 0),(-60, 60),(-60, 120),(-60, 180)
// (-90, -180),(-90, -120),(-90, -60),(-90, 0),(-90, 60),(-90, 120),(-90, 180)

class Grid
{
public:
  Grid(int32_t, int32_t);
  ~Grid();

  int32_t   getXDivs() { return m_slices; }
  int32_t   getYDivs() { return m_segments; }

  size_t gridSize() { return m_pts.size(); }
  std::pair<double_t, double_t> getPt(int32_t ndx);

  std::vector<std::pair<double_t, double_t>>& getPts() { return m_pts; }

private:
  int32_t              m_slices;
  int32_t              m_segments;

  std::vector<std::pair<double_t, double_t>>         m_pts;  // intersection points for lat & lon, in world coordinates

  void buildGrid();
};

#endif