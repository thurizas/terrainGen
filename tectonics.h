#ifndef _tectonics_h_
#define _tectonics_h_

#include "constants.h"
#include "common.h"
#include "tessellation.h"
#include <cstdint>
#include <random>



class plate
{
public:
	plate();

	static uint8_t genID() { return m_plateCnt++; }

	uint8_t      id() { return m_id; }
	
	void         rotAxis(sf::Vector3f a) { m_rotationalAxis = a; }
	sf::Vector3f rotAxis() { return m_rotationalAxis; }
	
	void         rotSpeed(float_t s) { m_rotationalSpeed = s;}
	float_t      rotSpeed() { return m_rotationalSpeed; }
	
	void         color(sf::Color c) { m_color = c; }
	sf::Color    color() { return m_color; }
	
	void         seedCenter(sf::Vector3f c) { m_seedCenter = c; }
	sf::Vector3f seedCenter() { return m_seedCenter; }

	void         hasCraton(bool b) { m_hasCraton = b; }
	bool         hasCraton() const { return m_hasCraton; }
	
	void         cratonCore(sf::Vector3f c) { m_cratonCore = c; }
	sf::Vector3f cratonCore() const { return m_cratonCore; }
	
	void         cratonRadius(float_t r) { m_cratonRadius = r; }
	float_t      cratonRadius() const { return m_cratonRadius; }

	void         addAngle(float_t a) { m_totalAngle += a; }
	float_t      totalAngle() { return m_totalAngle; }
	
	friend std::ostream& operator<<(std::ostream, const plate&);

private:
	static uint8_t m_plateCnt;
	
	// state of the plate...
	uint8_t        m_id;
	sf::Vector3f   m_rotationalAxis;
	float_t        m_rotationalSpeed;
	float_t        m_totalAngle;
	sf::Color      m_color;

	sf::Vector3f   m_seedCenter;
	bool           m_hasCraton = false;
	sf::Vector3f   m_cratonCore;
	float_t        m_cratonRadius = 0.0f;
};


class tectonics
{
public:
	//tectonics(uint8_t, int32_t, int32_t, std::mt19937*);
	tectonics(uint8_t, tessellation*, std::mt19937*);
	~tectonics();

	void updateState(float_t);

	void resetTime() { m_elapsedTime = 0.0f; }
	struct cell getCell(int32_t);
	float_t getElapsedTime() { return m_elapsedTime; }
	float_t getDeltaTime() { return m_dt; }

	sf::Color getPlateColor(int32_t);

private:
	uint8_t                  m_nbrPlates;
	tessellation*            m_pTess;
	std::mt19937*            m_pGen;
	std::vector<plate>       m_plates;            // vector of plate structures
	std::vector<int>         m_seeds;             // vector of seed location for Voronoi flood fill
	std::vector<struct cell> m_grid;              // cells on sphere at t
	std::vector<struct cell> m_initialGrid;       // cells on sphere at t = 0
	int32_t                  m_gridW;
	int32_t                  m_gridH;

	float_t                  m_elapsedTime = 0.0f; // in million years
	float_t                  m_dt = 0.5f;          // 1.0 million years per step

	void initTectonics();
	void initPlates();
	void suturePlates(uint8_t, uint8_t);


};

#endif

