#include "utility.h"
#include "constants.h"

#include <cmath>
#include <algorithm>
#include <vector>
#include <SFML/System/Vector3.hpp>

/**********************************************************************************************************************
 * Function: rotateVector
 *
 * Abstract: Let $v$ be a vector in \mathbb{R}^3 and let $k$ be a unit vector describing an axis of rotation about 
 *           which $v$ rotates by and angle \theta by the right-hand rule.  The rotated vector v_{rot} is given by
 *                v_{rot} = v\cos(\theta) + (k \cross V)\sin(\theta) + k(k \cdot v)(1-\cos(\theta))
 *
 * Input   : v -- [in] an SFML vector object that is to be rotated
 *           k -- [in] an SFML vector representing the axis of rotation
 *           a -- [in] the angle of rotation, in radians
 *
 * Returns :
 *
 * Written : () 
 *********************************************************************************************************************/
sf::Vector3f rotateVector(const sf::Vector3f& v, const sf::Vector3f& k, float_t a)
{
  float_t cosA = std::cos(a);
  float_t sinA = std::sin(a);
  float_t dot = k.x * v.x + k.y * v.y + k.z * v.z;

  sf::Vector3f cross(
    k.y * v.z - k.z * v.y,
    k.z * v.x - k.x * v.z,
    k.x * v.y - k.y * v.x
  );

  return sf::Vector3f(
    v.x * cosA + cross.x * sinA + k.x * dot * (1.0f - cosA),
    v.y * cosA + cross.y * sinA + k.y * dot * (1.0f - cosA),
    v.z * cosA + cross.z * sinA + k.z * dot * (1.0f - cosA)
  );
}

// Converts a 3D unit vector back to grid indices (Nearest-Neighbor for Plate ID)
//int vecToGridIndex(const sf::Vector3f& v, int gridW, int gridH)
//{
//  float lat = std::asin(std::clamp(v.z, -1.0f, 1.0f));
//  float lon = std::atan2(v.y, v.x);
//
//  int x = static_cast<int>(((lon + PI) / (2.0f * PI)) * gridW) % gridW;
//  if (x < 0) x += gridW;
//
//  int y = std::clamp(static_cast<int>(((PI * 0.5f - lat) / PI) * gridH), 0, gridH - 1);
//  return y * gridW + x;
//}

// Bilinearly samples elevation from a grid to prevent terrain striping
/*float sampleElevationBilinear(const std::vector<cell>& grid, const sf::Vector3f& v, int gridW, int gridH)
{
  float lat = std::asin(std::clamp(v.z, -1.0f, 1.0f));
  float lon = std::atan2(v.y, v.x);

  float fx = ((lon + PI) / (2.0f * PI)) * gridW - 0.5f;
  float fy = ((PI * 0.5f - lat) / PI) * gridH - 0.5f;

  int x0 = static_cast<int>(std::floor(fx));
  int y0 = static_cast<int>(std::floor(fy));
  float tx = fx - x0;
  float ty = fy - y0;

  int x1 = (x0 + 1) % gridW;
  x0 = ((x0 % gridW) + gridW) % gridW;
  if (x1 < 0) x1 += gridW;

  y0 = std::clamp(y0, 0, gridH - 1);
  int y1 = std::clamp(y0 + 1, 0, gridH - 1);

  float e00 = grid[y0 * gridW + x0].elevation;
  float e10 = grid[y0 * gridW + x1].elevation;
  float e01 = grid[y1 * gridW + x0].elevation;
  float e11 = grid[y1 * gridW + x1].elevation;

  float top = e00 * (1.0f - tx) + e10 * tx;
  float bot = e01 * (1.0f - tx) + e11 * tx;
  return top * (1.0f - ty) + bot * ty;
}*/

float_t getBuoyancyScore(const cell& initCell)
{
  if (initCell.isCraton) return 200.0f + initCell.elevation; 
  // Continental crust always overrides oceanic crust
  float base = (initCell.crust == crustType::CONTINENTAL) ? 100.0f : 0.0f;
  // Younger crust is warmer and more buoyant than old, cold crust
  return base - (initCell.age * 0.05f) + initCell.elevation;

}

