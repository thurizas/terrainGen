#ifndef _tessellation_h_
#define _tessellation_h_

#include <cstdint>
#include <vector>
#include <string>
#include <span>
#include <SFML/System/Vector2.hpp>
#include <SFML/System/Vector3.hpp>
#include "common.h"

struct cellEdge
{
  int32_t   neighborIdx;                  // neighboring cell index (-1 if no neighbor)
  point2d   v0;                           // edge origin (lat, lon) in radians
  point2d   v1;                           // edge destionation (lat, lon) in radians
};

struct globeVertex
{
  sf::Vector3f   pos;
  int32_t        cellIdx;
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
  //virtual std::vector<int32_t> getNeighbors(int32_t cellIdx) const = 0;
  virtual std::span<const int32_t> getNeighbors(int32_t cellIdx) const = 0;

  virtual void getCellPolygon(int32_t cellIdx, std::vector<point2d>& outVertices) const = 0;   // NEW
  virtual void getCellUniqueEdges(int32_t cellIdx, std::vector<cellEdge>& outEdges) const = 0; // NEW

  virtual int32_t getCellFaceHint(int32_t cellIdx) const { return -1; }

  virtual void buildGlobeMesh(std::vector<globeVertex>& outVerticies, std::vector<uint32_t>& outIndicies) const = 0;

  
};

#endif


