#ifndef _utility_h_
#define _utility_h_

#include <cmath>
#include <algorithm>
#include <vector>
#include <SFML/System/Vector3.hpp>

#include "common.h"
#include "constants.h"

// rotate vector v by angle a around axis k.  This uses Rodrigues' formula
sf::Vector3f rotateVector(const sf::Vector3f& v,  const sf::Vector3f& k, float_t a);

// Converts a 3D unit vector back to grid indices (Nearest-Neighbor for Plate ID)
int vecToGridIndex(const sf::Vector3f& v, int gridW, int gridH);

// Bilinearly samples elevation from a grid to prevent terrain striping
float sampleElevationBilinear(const std::vector<cell>& grid, const sf::Vector3f& v, int gridW, int gridH);

// computs subduction resistance
float_t getBuoyancyScore(const cell& initCell);


#endif
