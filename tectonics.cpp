#include "common.h"
#include "tectonics.h"
#include "utility.h"
#include "noise.h"

#include <iostream>

uint8_t plate::m_plateCnt = 0;

plate::plate() : m_id(genID())
{

}




tectonics::tectonics(uint8_t cnt, int32_t w, int32_t h, std::mt19937* pgen) : m_nbrPlates(cnt), m_gridW(w), m_gridH(h), m_pGen(pgen)
{
  initGrid();
  initTectonics();
  initPlates();
}

tectonics::~tectonics()
{

}

struct cell tectonics::getCell(int32_t ndx)
{
  int32_t cntCells = m_gridW * m_gridH;
  if ((ndx < 0) || (ndx > m_gridW * m_gridH))
  {
    return cell{ 0xFF, 0.0f, 0.0f };
  }
  else
  {
    return m_grid[ndx];
  }
}

sf::Color tectonics::getPlateColor(int32_t plateId)
{
  sf::Color clr = sf::Color::Transparent;

  if((plateId >= 0) && (plateId < m_plates.size()))
  { 
    clr = m_plates[plateId].color();
  }

  return clr;
}


void tectonics::initGrid()
{
  m_grid.resize(m_gridW * m_gridH);

  for (int32_t y = 0; y < m_gridH; ++y)
  {
    float_t v = static_cast<float_t>(y) / (m_gridH);
    float_t lat = PI / 2.0f - v * PI;

    for (int32_t x = 0; x < m_gridW; ++x)
    {
      float_t u = static_cast<float_t>(x) / (m_gridW);
      float_t lon = u * 2.0f * PI - PI;

      int32_t idx = y * m_gridW + x;
      m_grid[idx].lat = lat;
      m_grid[idx].lon = lon;
    }
  }
}


void tectonics::initTectonics()
{
  std::uniform_real_distribution<float_t> distAxis(-1.0f, 1.0f);
  std::uniform_real_distribution<float_t> distSpeed(1.5f, 10.0f);                    // realisting tectonic movement is 1.5 cm/year to 10.1 cm/year
  std::uniform_int_distribution<int>      distGrid(0, ((m_gridW * m_gridH) - 1));
  std::uniform_real_distribution<float_t> dist01(0.0f, 1.0f);
  std::uniform_real_distribution<float_t> distOffset(-0.25f, 0.25f);

  for (uint8_t ndx = 0; ndx < m_nbrPlates; ndx++)
  {
    plate   newPlate;

    // 1. Euler axis and speed
    sf::Vector3f axis(distAxis(*m_pGen), distAxis(*m_pGen), distAxis(*m_pGen));      // randomly choose an euler-axis
    float_t   mag = std::sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);

    newPlate.rotAxis(sf::Vector3f{axis.x/mag, axis.y/mag, axis.z/mag});
    newPlate.rotSpeed(distSpeed(*m_pGen));
    newPlate.color(sf::Color{ static_cast<uint8_t>(40 + (ndx * 30) % 210), 
                              static_cast<uint8_t>(40 + (ndx * 75) % 210), 
                              static_cast<uint8_t>(55 + (ndx * 110) % 200) });
    //m_plates.push_back(newPlate);  

    // 2. Voronoi seed centon on the sphere.
    int seedIdx = distGrid(*m_pGen);
    m_seeds.push_back(seedIdx);

    float_t seedLat = m_grid[seedIdx].lat;
    float_t seedLon = m_grid[seedIdx].lon;
    float_t cosLat = std::cos(seedLat);
    sf::Vector3f seedVec(cosLat * std::cos(seedLon), cosLat * std::sin(seedLon), std::sin(seedLat));
    newPlate.seedCenter(seedVec);

    bool giveCraton = (ndx < (m_nbrPlates / 2)) || (dist01(*m_pGen) < 0.25f);
    newPlate.hasCraton(giveCraton);

    if (giveCraton)
    {
      sf::Vector3f core(seedVec.x + distOffset(*m_pGen), seedVec.y + distOffset(*m_pGen), seedVec.z + distOffset(*m_pGen));
      float_t coreMag = std::sqrt(core.x * core.x + core.y * core.y + core.z * core.z);
      newPlate.cratonCore(sf::Vector3f(core.x / coreMag, core.y / coreMag, core.z / coreMag));
      newPlate.cratonRadius(0.25f + dist01(*m_pGen) * 0.15f);
    }
    m_plates.push_back(newPlate);

    m_grid[seedIdx].plateId = newPlate.id();
    m_grid[seedIdx].elevation = 0.2f;
  }
}

/**************************************************************************************************
 * Function: initPlates
 *
 * Abstract: Performs a spherical flood fill, simulating a spherical Voronoi cell algorithm.
 *
 * Input   :
 *
 * Returns :
 *
 * Written : Dec 2026 (gkhuber) 
 *************************************************************************************************/
void tectonics::initPlates()
{
  //std::vector<int> queue = m_seeds;
  //while (!queue.empty())
  //{
  //  std::vector<int> next;

  //  int32_t elemNbr = 0;

  //  for (int ndx : queue) 
  //  {
  //    int currentId = m_grid[ndx].plateId;

  //    int cx = ndx % m_gridW;
  //    int cy = ndx / m_gridW;

  //    sf::Vector2i neighbors[] = { {cx + 1, cy}, {cx - 1, cy}, {cx, cy + 1}, {cx, cy - 1} };
  //    for (const auto& n : neighbors)
  //    {
  //      // azmuthal wrapping west -> east, east -> west
  //      int wx = (n.x + m_gridW) % m_gridW;

  //      // polar wrapping, clamp at 90 degrees north and south.
  //      int wy = n.y;
  //      if (wy < 0 || wy >= m_gridH) continue;

  //      int idx = wy * m_gridW + wx;
  //      if (m_grid[idx].plateId == 0xFF)
  //      {
  //        m_grid[idx].plateId = currentId;
  //        next.push_back(idx);
  //      }
  //    }
  //  }
  //  queue = next;
  //}
  //m_initialGrid = m_grid;                    // make a copy of grid state at t = 0
  noise n;
  uint32_t worldSeed = (*m_pGen)();

  for (int32_t y = 0; y < m_gridH; y++)
  {
    for (int32_t x = 0; x < m_gridW; x++)
    {
      int32_t ndx = y * m_gridW + x;
      cell& c = m_grid[ndx];
      c.isCraton = false;

      float_t cosLat = std::cos(c.lat);
      sf::Vector3f pos(
        cosLat * std::cos(c.lon),
        cosLat * std::sin(c.lon),
        std::sin(c.lat)
      );

      // Domain-warp the 3D lookup coordinate so plate borders are jagged rather than straight arcs
      sf::Vector3f warpedPos(
        pos.x + 0.15f * n.fbm3D(pos * 1.5f, worldSeed + 11u),
        pos.y + 0.15f * n.fbm3D(pos * 1.5f, worldSeed + 23u),
        pos.z + 0.15f * n.fbm3D(pos * 1.5f, worldSeed + 37u)
      );

      // 1. Spherical Voronoi assignment (largest dot product = smallest great-circle angle)
      uint8_t bestPlate = 0;
      float_t bestDot = -2.0f;
      for (auto& p : m_plates)
      {
        sf::Vector3f s = p.seedCenter();
        float_t d = warpedPos.x * s.x + warpedPos.y * s.y + warpedPos.z * s.z;
        if (d > bestDot)
        {
          bestDot = d;
          bestPlate = p.id();
        }
      }
      c.plateId = bestPlate;

      // 2. Craton check (only for plates where hasCraton() is true)
      const plate& assignedPlate = m_plates[bestPlate];
      if (assignedPlate.hasCraton())
      {
        sf::Vector3f core = assignedPlate.cratonCore();
        float_t dotCraton = std::clamp(
          pos.x * core.x + pos.y * core.y + pos.z * core.z,
          -1.0f, 1.0f
        );

        float_t angularDist = std::acos(dotCraton);
        float_t noisyRadius = assignedPlate.cratonRadius() + 0.08f * n.fbm3D(pos * 3.0f, worldSeed + 53u);

        if (angularDist < noisyRadius)
        {
          c.isCraton = true;
        }
      }

      // 3. Initial crust type, elevation, and age
      float_t terrainNoise = n.fbm3D(pos * 1.8f, worldSeed + 71u);
      if (c.isCraton)
      {
        c.crust = crustType::CONTINENTAL;
        c.elevation = 0.15f + std::max(0.0f, terrainNoise * 0.25f);
        c.age = 2500.0f;
      }
      else if (assignedPlate.hasCraton() && terrainNoise > -0.10f)
      {
        c.crust = crustType::CONTINENTAL;
        c.elevation = terrainNoise * 0.35f;
        c.age = 400.0f;
      }
      else
      {
        c.crust = crustType::OCEANIC;
        c.elevation = -0.25f + terrainNoise * 0.18f;
        c.age = 60.0f + (terrainNoise + 1.0f) * 40.0f;
      }
    }
  }

  m_initialGrid = m_grid; // Snapshot state at t = 0
}



/**********************************************************************************************************************
 * Function: updateState
 *
 * Abstract: uses inverse advection to determine what cell moved into a given cell.  This helps eliminate several 
 *           problems:
 *              (1) unmoved plaes 
 *              (2) polar pincing and holes
 *              (3) overwritting elevations
 *
 * Input   : dt -- [in] time interval to calculate movement through
 *
 * Returns :
 *
 * Written : () 
 *********************************************************************************************************************/
void tectonics::updateState(float_t dt)
{
  // Advance cumulative rotation angle for each plate
  for (auto& plate : m_plates)
  {
    float omega = (plate.rotSpeed() * CMPERYR2KMPERMYR) / EARTH_RADIUS;
    plate.addAngle(omega * dt); // totalAngle += omega * dt
  }

  std::vector<cell> nextGrid = m_grid;

  for (int32_t ndx = 0; ndx < m_gridH * m_gridW; ndx++)
  {
    int x = ndx % m_gridW;
    int y = ndx / m_gridW;

    float cosLat = std::cos(m_grid[ndx].lat);
    sf::Vector3f pos( cosLat * std::cos(m_grid[ndx].lon), cosLat * std::sin(m_grid[ndx].lon), std::sin(m_grid[ndx].lat) );
      
    // 1.subduction priority: check all plates and pick the most buoyant
    uint8_t resolvedPlateId = 0xFF;
    crustType resolvedCrust = crustType::OCEANIC;
    float bestBuoyancy = -1e9f;
    int overlapCount = 0;

    for (uint8_t id = 0; id < m_plates.size(); id++)
    {
      sf::Vector3f originPos = rotateVector(pos, m_plates[id].rotAxis(), -m_plates[id].totalAngle());
      int initIdx = vecToGridIndex(originPos, m_gridW, m_gridH);

      if (m_initialGrid[initIdx].plateId == id)
      {
        overlapCount++;
        float score = getBuoyancyScore(m_initialGrid[initIdx]);
        if (score > bestBuoyancy)
        {
          bestBuoyancy = score;
          resolvedPlateId = id;
          resolvedCrust = m_initialGrid[initIdx].crust;
        }
      }
    }

    // 2. Divergent Rift Generation: fill 0xFF gaps with new oceanic crust from adjacent plates
    if (resolvedPlateId == 0xFF)
    {
      uint8_t inheritedPlate = 0xFF;

      // Check 4-connected neighbors in previous frame (wrapping X across dateline)
      int leftX = (x - 1 + m_gridW) % m_gridW;
      int rightX = (x + 1) % m_gridW;
      int neighbors[4] = {
          y * m_gridW + leftX,
          y * m_gridW + rightX,
          (y > 0) ? (y - 1) * m_gridW + x : -1,
          (y + 1 < m_gridH) ? (y + 1) * m_gridW + x : -1
      };

      for (int nIdx : neighbors)
      {
        if (nIdx >= 0 && m_grid[nIdx].plateId != 0xFF)
        {
          inheritedPlate = m_grid[nIdx].plateId;
          break;
        }
      }

      if (inheritedPlate != 0xFF)
      {
        // Accrete new oceanic lithosphere onto the retreating plate
        nextGrid[ndx].plateId = inheritedPlate;
        nextGrid[ndx].crust = crustType::OCEANIC;
        nextGrid[ndx].elevation = -0.15f; // Mid-ocean ridge elevation (shallower than abyssal plain)
        nextGrid[ndx].age = 0.0f;

        // Record this newly formed crust into m_initialGrid at its inverse-rotated origin
        // so it moves rigidly with the plate in future frames
        sf::Vector3f originPos = rotateVector(pos, m_plates[inheritedPlate].rotAxis(), -m_plates[inheritedPlate].totalAngle());
        int initIdx = vecToGridIndex(originPos, m_gridW, m_gridH);
        if (m_initialGrid[initIdx].plateId == 0xFF)
        {
          m_initialGrid[initIdx].plateId = inheritedPlate;
          m_initialGrid[initIdx].crust = crustType::OCEANIC;
          m_initialGrid[initIdx].elevation = -0.15f;
          m_initialGrid[initIdx].age = 0.0f;
        }
      }
      else
      {
        nextGrid[ndx].plateId = 0xFF;
        nextGrid[ndx].elevation = -0.45f;
      }
      continue;
    }

    // 3. Advect elevation & age for existing crust
    nextGrid[ndx].plateId = resolvedPlateId;
    nextGrid[ndx].crust = resolvedCrust;
    nextGrid[ndx].age = m_grid[ndx].age + dt;
    nextGrid[ndx].isCraton = m_initialGrid[ndx].isCraton;

    plate& activePlate = m_plates[resolvedPlateId];
    float omega = (activePlate.rotSpeed() * CMPERYR2KMPERMYR) / EARTH_RADIUS;
    float deltaAngle = omega * dt;

    sf::Vector3f prevPos = rotateVector(pos, activePlate.rotAxis(), -deltaAngle);
    float advectedElev = sampleElevationBilinear(m_grid, prevPos, m_gridW, m_gridH);

    // 4. Tectonic uplift (subduction/collision) vs. thermal subsidence
    if (overlapCount > 1)
    {
      // Active convergence zone: overriding plate uplifts into coastal mountains or island arcs
      float upliftRate = (resolvedCrust == crustType::CONTINENTAL) ? 0.020f : 0.012f;
      nextGrid[ndx].elevation = std::min(1.0f, advectedElev + upliftRate * dt);
    }
    else if (resolvedCrust == crustType::OCEANIC)
    {
      // Oceanic crust cools and sinks deeper as it ages away from the mid-ocean ridge
      float targetDepth = std::max(-0.45f, -0.15f - (nextGrid[ndx].age * 0.003f));
      nextGrid[ndx].elevation = advectedElev + (targetDepth - advectedElev) * std::min(1.0f, 0.05f * dt);
    }
    else
    {
      // Passive continental erosion toward sea level
      if(nextGrid[ndx].isCraton)
        nextGrid[ndx].elevation = std::max(0.12f, advectedElev * (1.0f - 0.0002f * dt));
      else
        nextGrid[ndx].elevation = advectedElev * (1.0f - 0.002f * dt);
    }
  }

  m_grid = std::move(nextGrid);
  m_elapsedTime += dt;
}


