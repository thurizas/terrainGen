#ifndef _common_h_
#define _common_h_

#include <cstdint>
#include <cmath>
#include <SFML/System/Vector2.hpp>
#include <SFML/System/Vector3.hpp>
#include <utility>

using Vector2d = sf::Vector2<double_t>;
using Vector3d = sf::Vector3<double_t>;
using point2d = std::pair<double_t, double_t> ;

enum class crustType : uint8_t {OCEANIC=0, CONTINENTAL=1};

struct cell
{
	uint8_t      plateId = 0xFF;                   // 0xFF : represent a cell not assigned to a plate yet
	float_t      elevation = -0.2f;                // oceanic < 0.0f, continental > 0.0f;
	float_t      lat = 0.0f;                       // radians [-PI/2, PI/2]
	float_t      lon = 0.f;                        // in radians [-PI, PI)
	sf::Vector3f pos = { 0.0f, 0.0f, 1.0f };       // precomputed unit vector on shere
	crustType    crust = crustType::OCEANIC;       
	float_t      age = 0.0f;                       // age in million of years
	bool         isCraton = false;                 // does plate have a craton
};

struct plateSeed
{
	sf::Vector3f  center;                           // unit vector on sphere for Voronoi plate
	bool          hasCraton = false;
	sf::Vector3f  cratonCore;                       // unit vector co center (offset from plate center)
	float_t       cratonRadius = 0.35f;             // angular radius in radians (~20 degrees
};

#endif
