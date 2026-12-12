
#include "rectTess.h"
#include <cmath>
#include <algorithm>

rectTess::rectTess(int32_t gridW, int32_t gridH) : m_gridW(gridW), m_gridH(gridH)
{
  m_neighbors.resize(m_gridW * m_gridH);
  for (int32_t y = 0; y < m_gridH; ++y)
  {
    for (int32_t x = 0; x < m_gridW; ++x)
    {
      int32_t idx = y * m_gridW + x;
      auto& nl = m_neighbors[idx];
      int32_t leftX = (x - 1 + m_gridW) % m_gridW;
      int32_t rightX = (x + 1) % m_gridW;

      nl.ids[nl.cnt++] = y * m_gridW + leftX;
      nl.ids[nl.cnt++] = y * m_gridW + rightX;
      if (y > 0) nl.ids[nl.cnt++] = (y - 1) * m_gridW + x;
      if (y + 1 < m_gridH) nl.ids[nl.cnt++] = (y + 1) * m_gridW + x;
    }
  }
}

void rectTess::initCells(std::vector<cell>& grid) const
{
  grid.resize(m_gridW * m_gridH);
  for (int32_t idx = 0; idx < m_gridW * m_gridH; ++idx)
  {
    auto [lat, lon] = cellOriginLatLon(idx);
    grid[idx].lat = lat;
    grid[idx].lon = lon;
    float_t cosLat = std::cos(lat);
    grid[idx].pos = { cosLat * std::cos(lon), cosLat * std::sin(lon), std::sin(lat) };
  }
}

std::span<const int32_t> rectTess::getNeighbors(int32_t cellIdx) const
{
  if (cellIdx < 0 || cellIdx >= static_cast<int32_t>(m_neighbors.size()))
    return {};
  const auto& nl = m_neighbors[cellIdx];
  return std::span<const int32_t>(nl.ids.data(), nl.cnt);
}

int32_t rectTess::vecToCellIndex(const sf::Vector3f& v) const
{
  float_t lat = std::asin(std::clamp(v.z, -1.0f, 1.0f));
  float_t lon = std::atan2(v.y, v.x);

  int32_t x = static_cast<int32_t>(((lon + static_cast<float_t>(PI)) / (2.0f * static_cast<float_t>(PI))) * m_gridW) % m_gridW;
  if (x < 0) x += m_gridW;

  int32_t y = std::clamp(
    static_cast<int32_t>(((static_cast<float_t>(PI) * 0.5f - lat) / static_cast<float_t>(PI)) * m_gridH),
    0, m_gridH - 1);

  return y * m_gridW + x;
}

float_t rectTess::sampleElevation(const std::vector<cell>& grid, const sf::Vector3f& v) const
{
  float_t lat = std::asin(std::clamp(v.z, -1.0f, 1.0f));
  float_t lon = std::atan2(v.y, v.x);

  float_t fx = ((lon + static_cast<float_t>(PI)) / (2.0f * static_cast<float_t>(PI))) * m_gridW - 0.5f;
  float_t fy = ((static_cast<float_t>(PI) * 0.5f - lat) / static_cast<float_t>(PI)) * m_gridH - 0.5f;

  int32_t x0 = static_cast<int32_t>(std::floor(fx));
  int32_t y0 = static_cast<int32_t>(std::floor(fy));
  float_t tx = fx - x0;
  float_t ty = fy - y0;

  int32_t x1 = (x0 + 1) % m_gridW;
  x0 = ((x0 % m_gridW) + m_gridW) % m_gridW;
  if (x1 < 0) x1 += m_gridW;

  y0 = std::clamp(y0, 0, m_gridH - 1);
  int32_t y1 = std::clamp(y0 + 1, 0, m_gridH - 1);

  float_t e00 = grid[y0 * m_gridW + x0].elevation;
  float_t e10 = grid[y0 * m_gridW + x1].elevation;
  float_t e01 = grid[y1 * m_gridW + x0].elevation;
  float_t e11 = grid[y1 * m_gridW + x1].elevation;

  float_t top = e00 * (1.0f - tx) + e10 * tx;
  float_t bot = e01 * (1.0f - tx) + e11 * tx;
  return top * (1.0f - ty) + bot * ty;
}

//std::vector<int32_t> rectTess::getNeighbors(int32_t cellIdx) const
//{
//  int32_t x = cellIdx % m_gridW;
//  int32_t y = cellIdx / m_gridW;
//
//  int32_t leftX = (x - 1 + m_gridW) % m_gridW;
//  int32_t rightX = (x + 1) % m_gridW;
//
//  std::vector<int32_t> neighbors;
//  neighbors.reserve(4);
//  neighbors.push_back(y * m_gridW + leftX);
//  neighbors.push_back(y * m_gridW + rightX);
//  if (y > 0) neighbors.push_back((y - 1) * m_gridW + x);
//  if (y + 1 < m_gridH) neighbors.push_back((y + 1) * m_gridW + x);
//
//  return neighbors;
//}

void rectTess::getCellPolygon(int32_t cellIdx, std::vector<point2d>& outVertices) const
{
  outVertices.clear();
  if (cellIdx < 0 || cellIdx >= m_gridW * m_gridH)
    return;

  int32_t x = cellIdx % m_gridW;
  int32_t y = cellIdx / m_gridW;

  auto [latTop, lonLeft] = cellOriginLatLon(cellIdx);

  float_t dLon = 2.0f * static_cast<float_t>(PI) / m_gridW;
  float_t dLat = static_cast<float_t>(PI) / m_gridH;

  float_t lonRight = (x == m_gridW - 1) ? static_cast<float_t>(PI) : std::min(static_cast<float_t>(PI), lonLeft + dLon);
  float_t latBot = (y == m_gridH - 1) ? (-static_cast<float_t>(PI) * 0.5f) : std::max(-static_cast<float_t>(PI) * 0.5f, latTop - dLat);

  outVertices.push_back({ latTop, lonLeft });
  outVertices.push_back({ latTop, lonRight });
  outVertices.push_back({ latBot, lonRight });
  outVertices.push_back({ latBot, lonLeft });
}

void rectTess::getCellUniqueEdges(int32_t cellIdx, std::vector<cellEdge>& outEdges) const
{
  outEdges.clear();
  if (cellIdx < 0 || cellIdx >= m_gridW * m_gridH)
    return;

  int32_t x = cellIdx % m_gridW;
  int32_t y = cellIdx / m_gridW;

  auto [latTop, lonLeft] = cellOriginLatLon(cellIdx);
  float_t dLon = 2.0f * static_cast<float_t>(PI) / m_gridW;
  float_t dLat = static_cast<float_t>(PI) / m_gridH;

  float_t lonRight = (x == m_gridW - 1) ? static_cast<float_t>(PI) : std::min(static_cast<float_t>(PI), lonLeft + dLon);
  float_t latBot = (y == m_gridH - 1) ? (-static_cast<float_t>(PI) * 0.5f) : std::max(-static_cast<float_t>(PI) * 0.5f, latTop - dLat);

  // Right edge (TopRight -> BottomRight), skipping antimeridian wrap
  if (x + 1 < m_gridW)
  {
    int32_t rightIdx = y * m_gridW + (x + 1);
    outEdges.push_back({ rightIdx, { latTop, lonRight }, { latBot, lonRight } });
  }

  // Bottom edge (BottomLeft -> BottomRight)
  if (y + 1 < m_gridH)
  {
    int32_t bottomIdx = (y + 1) * m_gridW + x;
    outEdges.push_back({ bottomIdx, { latBot, lonLeft }, { latBot, lonRight } });
  }
}

//void rectTess::getCellRenderBounds(int32_t cellIdx, const cell& c, point2d& topLeft, point2d& topRight, point2d& botLeft, point2d& botRight, int32_t& rightNeighborIdx, int32_t& bottomNeighborIdx) const
//{
//  int32_t x = cellIdx % m_gridW;
//  int32_t y = cellIdx / m_gridW;
//
//  float_t dLon = 2.0f * static_cast<float_t>(PI) / m_gridW;
//  float_t dLat = static_cast<float_t>(PI) / m_gridH;
//
//  float_t lonLeft = c.lon;
//  float_t lonRight = (x == m_gridW - 1) ? static_cast<float_t>(PI) : std::min(static_cast<float_t>(PI), c.lon + dLon);
//  float_t latTop = c.lat;
//  float_t latBot = (y == m_gridH - 1) ? (-static_cast<float_t>(PI) * 0.5f) : std::max(-static_cast<float_t>(PI) * 0.5f, c.lat - dLat);
//
//  topLeft = { latTop, lonLeft };
//  topRight = { latTop, lonRight };
//  botLeft = { latBot, lonLeft };
//  botRight = { latBot, lonRight };
//
//  rightNeighborIdx = (x + 1 < m_gridW) ? (y * m_gridW + (x + 1)) : -1;
//  bottomNeighborIdx = (y + 1 < m_gridH) ? ((y + 1) * m_gridW + x) : -1;
//}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
// helper functions
std::pair<float_t, float_t> rectTess::cellOriginLatLon(int32_t cellIdx) const
{
  int32_t x = cellIdx % m_gridW;
  int32_t y = cellIdx / m_gridW;

  float_t v = static_cast<float_t>(y) / m_gridH;
  float_t u = static_cast<float_t>(x) / m_gridW;

  float_t latTop = static_cast<float_t>(PI) / 2.0f - v * static_cast<float_t>(PI);
  float_t lonLeft = u * 2.0f * static_cast<float_t>(PI) - static_cast<float_t>(PI);
  return { latTop, lonLeft };
}


