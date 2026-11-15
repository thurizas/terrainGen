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
    for (auto& plate : m_plates)
    {
      float omega = (plate.rotSpeed() * CMPERYR2KMPERMYR) / EARTH_RADIUS;
      plate.addAngle(omega * dt);
    }

    std::vector<cell> nextGrid = m_grid;
    std::vector<int> riftQueue;
    riftQueue.reserve(m_gridW * 4);

    // Track which initial cells were subducted this tick so we recycle them after the loop
    std::vector<int> subductedInitIndices;
    constexpr int MAX_PLATES = 32;
    int contOverlap[MAX_PLATES][MAX_PLATES];

    for (int32_t ndx = 0; ndx < m_gridH * m_gridW; ndx++)
    {
      float cosLat = std::cos(m_grid[ndx].lat);
      sf::Vector3f pos(
        cosLat * std::cos(m_grid[ndx].lon),
        cosLat * std::sin(m_grid[ndx].lon),
        std::sin(m_grid[ndx].lat));

      // 1. Subduction priority: pick the most buoyant overlapping plate
      uint8_t resolvedPlateId = 0xFF;
      int resolvedInitIdx = -1;
      crustType resolvedCrust = crustType::OCEANIC;
      float bestBuoyancy = -1e9f;
      int overlapCount = 0;

      // Store candidate initIndices to recycle losing oceanic plates
      struct Hit { uint8_t id; int initIdx; crustType crust; };
      Hit hits[16];
      int hitCount = 0;

      for (uint8_t id = 0; id < m_plates.size(); id++)
      {
        sf::Vector3f originPos = rotateVector(pos, m_plates[id].rotAxis(), -m_plates[id].totalAngle());
        int initIdx = vecToGridIndex(originPos, m_gridW, m_gridH);

        if (m_initialGrid[initIdx].plateId == id)
        {
          overlapCount++;
          if (hitCount < 16)
            hits[hitCount++] = { id, initIdx, m_initialGrid[initIdx].crust };

          float score = getBuoyancyScore(m_initialGrid[initIdx]);
          if (score > bestBuoyancy)
          {
            bestBuoyancy = score;
            resolvedPlateId = id;
            resolvedInitIdx = initIdx;
            resolvedCrust = m_initialGrid[initIdx].crust;
          }
        }
      }

      // Recycle subducted oceanic crust so it doesn't pass under a plate and re-emerge
      if (overlapCount > 1)
      {
        for (int i = 0; i < hitCount; i++)
        {
          for (int j = i + 1; j < hitCount; j++)
          {
            uint8_t a = hits[i].id;
            uint8_t b = hits[j].id;

            if (a < MAX_PLATES && b < MAX_PLATES)
            {
              contOverlap[a][b]++;
              contOverlap[b][a]++;
            }          
            if (hits[i].id != resolvedPlateId && hits[i].crust == crustType::OCEANIC)
              subductedInitIndices.push_back(hits[i].initIdx);
          }

        }
      }

      // Defer rift gaps to a clean BFS pass after all rigid plates are placed
      if (resolvedPlateId == 0xFF)
      {
        nextGrid[ndx].plateId = 0xFF;
        nextGrid[ndx].isCraton = false;
        nextGrid[ndx].elevation = -0.45f;
        riftQueue.push_back(ndx);
        continue;
      }

      // 3. Advect plate attributes from the winning plate's initial cell
      nextGrid[ndx].plateId = resolvedPlateId;
      nextGrid[ndx].crust = resolvedCrust;
      nextGrid[ndx].isCraton = m_initialGrid[resolvedInitIdx].isCraton;
      nextGrid[ndx].age = m_initialGrid[resolvedInitIdx].age + m_elapsedTime + dt;

      plate& activePlate = m_plates[resolvedPlateId];
      float omega = (activePlate.rotSpeed() * CMPERYR2KMPERMYR) / EARTH_RADIUS;
      sf::Vector3f prevPos = rotateVector(pos, activePlate.rotAxis(), -(omega * dt));
      float advectedElev = sampleElevationBilinear(m_grid, prevPos, m_gridW, m_gridH);

      // 4. Tectonic uplift vs. thermal subsidence
      if (overlapCount > 1)
      {
        float upliftRate = (resolvedCrust == crustType::CONTINENTAL) ? 0.020f : 0.012f;
        nextGrid[ndx].elevation = std::min(1.0f, advectedElev + upliftRate * dt);
      }
      else if (resolvedCrust == crustType::OCEANIC)
      {
        float targetDepth = std::max(-0.45f, -0.15f - (nextGrid[ndx].age * 0.003f));
        nextGrid[ndx].elevation = advectedElev + (targetDepth - advectedElev) * std::min(1.0f, 0.05f * dt);
      }
      else
      {
        float decay = nextGrid[ndx].isCraton ? 0.0002f : 0.002f;
        float floorElev = nextGrid[ndx].isCraton ? 0.12f : 0.0f;
        nextGrid[ndx].elevation = std::max(floorElev, advectedElev * (1.0f - decay * dt));
      }
    }

    // Apply subduction recycling after the read pass finishes
    for (int idx : subductedInitIndices)
      m_initialGrid[idx].plateId = 0xFF;

    // 2. Multi-pass BFS rift accretion: fills rifts symmetrically from both retreating edges
    size_t head = 0;
    while (head < riftQueue.size())
    {
      int ndx = riftQueue[head++];
      int x = ndx % m_gridW;
      int y = ndx / m_gridW;

      int leftX = (x - 1 + m_gridW) % m_gridW;
      int rightX = (x + 1) % m_gridW;
      int neighbors[4] = {
          y * m_gridW + leftX,
          y * m_gridW + rightX,
          (y > 0) ? (y - 1) * m_gridW + x : -1,
          (y + 1 < m_gridH) ? (y + 1) * m_gridW + x : -1
      };

      uint8_t inheritedPlate = 0xFF;
      for (int nIdx : neighbors)
      {
        if (nIdx >= 0 && nextGrid[nIdx].plateId != 0xFF)
        {
          inheritedPlate = nextGrid[nIdx].plateId;
          break;
        }
      }

      if (inheritedPlate != 0xFF)
      {
        nextGrid[ndx].plateId = inheritedPlate;
        nextGrid[ndx].crust = crustType::OCEANIC;
        nextGrid[ndx].isCraton = false;
        nextGrid[ndx].elevation = -0.15f;
        nextGrid[ndx].age = 0.0f;

        float cosLat = std::cos(m_grid[ndx].lat);
        sf::Vector3f pos(
          cosLat * std::cos(m_grid[ndx].lon),
          cosLat * std::sin(m_grid[ndx].lon),
          std::sin(m_grid[ndx].lat));

        sf::Vector3f originPos = rotateVector(pos, m_plates[inheritedPlate].rotAxis(), -m_plates[inheritedPlate].totalAngle());
        int initIdx = vecToGridIndex(originPos, m_gridW, m_gridH);
        if (m_initialGrid[initIdx].plateId == 0xFF)
        {
          m_initialGrid[initIdx].plateId = inheritedPlate;
          m_initialGrid[initIdx].crust = crustType::OCEANIC;
          m_initialGrid[initIdx].isCraton = false;
          m_initialGrid[initIdx].elevation = -0.15f;
          m_initialGrid[initIdx].age = -m_elapsedTime; // So age = m_initialGrid.age + m_elapsedTime starts at 0
        }
      }
      else
      {
        // Still surrounded by 0xFF; re-queue for the next inward ring
        riftQueue.push_back(ndx);
      }
    }

    m_grid = std::move(nextGrid);

    constexpr int SUTURE_THRESHOLD = 20;
    for (uint8_t a = 0; a < m_plates.size() && a < MAX_PLATES; a++)
    {
      for (uint8_t b = a + 1; b < m_plates.size() && b < MAX_PLATES; b++)
      {
        suturePlates(a, b);
        break;
      }
    }

    m_elapsedTime += dt;
}


void tectonics::suturePlates(uint8_t plateA, uint8_t plateB)
{
  // Count continental cells to let the larger continent act as the survivor
  int countA = 0;
  int countB = 0;
  for (const auto& c : m_initialGrid)
  {
    if (c.crust == crustType::CONTINENTAL)
    {
      if (c.plateId == plateA) countA++;
      else if (c.plateId == plateB) countB++;
    }
  }

  if (countA == 0 || countB == 0)
    return;

  uint8_t survivorId = (countA >= countB) ? plateA : plateB;
  uint8_t absorbedId = (countA >= countB) ? plateB : plateA;

  plate& survivor = m_plates[survivorId];
  plate& absorbed = m_plates[absorbedId];

  std::vector<int> transferredIndices;

  // 1. Re-map absorbed plate cells into the survivor's initial reference frame
  for (int idx = 0; idx < m_gridW * m_gridH; idx++)
  {
    if (m_initialGrid[idx].plateId != absorbedId)
      continue;

    float cosLat = std::cos(m_initialGrid[idx].lat);
    sf::Vector3f initVec(
      cosLat * std::cos(m_initialGrid[idx].lon),
      cosLat * std::sin(m_initialGrid[idx].lon),
      std::sin(m_initialGrid[idx].lat));

    // Forward to current world position, then backward into survivor's initial frame
    sf::Vector3f worldPos = rotateVector(initVec, absorbed.rotAxis(), absorbed.totalAngle());
    sf::Vector3f survivorInitVec = rotateVector(worldPos, survivor.rotAxis(), -survivor.totalAngle());
    int targetIdx = vecToGridIndex(survivorInitVec, m_gridW, m_gridH);

    cell& src = m_initialGrid[idx];
    cell& dst = m_initialGrid[targetIdx];

    if (dst.plateId == survivorId && dst.crust == crustType::CONTINENTAL && src.crust == crustType::CONTINENTAL)
    {
      // Suture zone: thicken crust into an interior mountain range
      dst.elevation = std::min(1.0f, std::max(dst.elevation, src.elevation) + 0.25f);
      dst.isCraton = dst.isCraton || src.isCraton;
      transferredIndices.push_back(targetIdx);
    }
    else if (dst.plateId != survivorId || dst.crust == crustType::OCEANIC)
    {
      // Claim empty mantle space or override oceanic margin with accreted terrane
      dst.plateId = survivorId;
      dst.crust = src.crust;
      dst.isCraton = src.isCraton;
      dst.elevation = src.elevation;
      dst.age = src.age;
      transferredIndices.push_back(targetIdx);
    }

    // Clear the old absorbed cell
    src.plateId = 0xFF;
    src.isCraton = false;
  }

  // 2. Patch single-cell resampling pinholes inside the newly welded landmass
  for (int idx : transferredIndices)
  {
    int x = idx % m_gridW;
    int y = idx / m_gridW;
    int neighbors[4] = {
        y * m_gridW + ((x - 1 + m_gridW) % m_gridW),
        y * m_gridW + ((x + 1) % m_gridW),
        (y > 0) ? (y - 1) * m_gridW + x : -1,
        (y + 1 < m_gridH) ? (y + 1) * m_gridW + x : -1
    };

    for (int nIdx : neighbors)
    {
      if (nIdx >= 0 && m_initialGrid[nIdx].plateId == 0xFF)
      {
        m_initialGrid[nIdx].plateId = survivorId;
        m_initialGrid[nIdx].crust = m_initialGrid[idx].crust;
        m_initialGrid[nIdx].isCraton = m_initialGrid[idx].isCraton;
        m_initialGrid[nIdx].elevation = m_initialGrid[idx].elevation;
        m_initialGrid[nIdx].age = m_initialGrid[idx].age;
      }
    }
  }

  // 3. Slow the larger merged continent slightly (mass-weighted damping)
  float massRatio = static_cast<float>(std::max(countA, countB)) / static_cast<float>(countA + countB);
  survivor.rotSpeed(survivor.rotSpeed() * massRatio);
  absorbed.rotSpeed(0.0f);
}


