#ifndef _tessellation_h_
#ifndef _tessellation_h_
#define _tessellation_h_

#include <cstdint>
#include <vector>
#include <string>
#include <SFML/System/Vector2.hpp>
#include <SFML/System/Vector3.hpp>
#include "common.h"

class tessellation
{
public:
  virtual ~tessellation() = default;

  virtual std::string getName() const = 0;
  virtual int32_t getCellCount() const = 0;

  // Initializes the base cell coordinates (lat, lon)
  virtual void initCells(std::vector<cell>& grid) const = 0;

  // Maps a 3D unit vector on the sphere to the nearest cell index
  virtual int32_t vecToCellIndex(const sf::Vector3f& v) const = 0;

  // Bilinearly (or barycentrically) interpolates elevation at 3D unit vector v
  virtual float_t sampleElevation(const std::vector<cell>& grid, const sf::Vector3f& v) const = 0;

  // Returns valid neighbor cell indices for BFS rift accretion and pinhole patching
  virtual std::vector<int32_t> getNeighbors(int32_t cellIdx) const = 0;

  // Returns the 4 corner coordinates (lat, lon) in radians for quad rendering:
  // [0]=TopLeft, [1]=TopRight, [2]=BottomLeft, [3]=BottomRight
  // Also indicates whether right/bottom neighbors exist for border line generation
  virtual void getCellRenderBounds(int32_t cellIdx, const cell& c, point2d& topLeft, point2d& topRight, point2d& botLeft, point2d& botRight, int32_t& rightNeighborIdx, int32_t& bottomNeighborIdx) const = 0;
};

#endif


#endif
