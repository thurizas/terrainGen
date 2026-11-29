#ifndef _tessellation_h_
#define _tessellation_h_

#include <cstdint>
#include <vector>
#include <string>
#include <SFML/System/Vector2.hpp>
#include <SFML/System/Vector3.hpp>
#include "common.h"

struct cellEdge
{
  int32_t   neighborIdx;                  // neighboring cell index (-1 if no neighbor)
  point2d   v0;                           // edge origin (lat, lon) in radians
  point2d   v1;                           // edge destionation (lat, lon) in radians
};

class tessellation
{
public:
  tessellation() = default;
  virtual ~tessellation() = default;

  virtual std::string getName() const = 0;
  virtual int32_t getCellCount() const = 0;


  virtual void initCells(std::vector<cell>& grid) const = 0;               
  virtual int32_t vecToCellIndex(const sf::Vector3f& v) const = 0;
  virtual float_t sampleElevation(const std::vector<cell>& grid, const sf::Vector3f& v) const = 0;
  virtual std::vector<int32_t> getNeighbors(int32_t cellIdx) const = 0;

  virtual void getCellPolygon(int32_t cellIdx, std::vector<point2d>& outVertices) const = 0;   // NEW
  virtual void getCellUniqueEdges(int32_t cellIdx, std::vector<cellEdge>& outEdges) const = 0; // NEW

  // Returns the 4 corner coordinates (lat, lon) in radians for quad rendering:
  // [0]=TopLeft, [1]=TopRight, [2]=BottomLeft, [3]=BottomRight
  // Also indicates whether right/bottom neighbors exist for border line generation
  //virtual void getCellRenderBounds(int32_t cellIdx, const cell& c, point2d& topLeft, point2d& topRight, point2d& botLeft, point2d& botRight, int32_t& rightNeighborIdx, int32_t& bottomNeighborIdx) const = 0;
};

#endif


