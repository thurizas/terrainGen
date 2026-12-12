#ifndef _recttess_h_
#define _recttess_h_

#include "common.h"
#include "tessellation.h"
#include "constants.h"

class rectTess : public tessellation
{
public:
  rectTess(int32_t gridW, int32_t gridH);
  ~rectTess() override = default;

  std::string getName() const override { return "rectangular"; }
  int32_t getCellCount() const override { return m_gridW * m_gridH; }

  void initCells(std::vector<cell>& grid) const override;
  int32_t vecToCellIndex(const sf::Vector3f& v) const override;
  float_t sampleElevation(const std::vector<cell>& grid, const sf::Vector3f& v) const override;
  //std::vector<int32_t> getNeighbors(int32_t cellIdx) const override;
  std::span<const int32_t> getNeighbors(int32_t cellIdx) const override;

  virtual void getCellPolygon(int32_t cellIdx, std::vector<point2d>& outVertices) const;
  virtual void getCellUniqueEdges(int32_t cellIdx, std::vector<cellEdge>& outEdges) const; 

  //void getCellRenderBounds(int32_t cellIdx, const cell& c, point2d& topLeft, point2d& topRight, point2d& botLeft, std::pair<double_t, double_t>& botRight, int32_t& rightNeighborIdx, int32_t& bottomNeighborIdx) const override;

private:
  int32_t m_gridW;
  int32_t m_gridH;

  struct NeighborList {
    std::array<int32_t, 4> ids;
    uint8_t                cnt = 0;
  };
  std::vector<NeighborList>  m_neighbors;


  std::pair<float_t, float_t> cellOriginLatLon(int32_t cellIdx) const;

};

#endif

