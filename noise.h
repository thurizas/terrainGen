/*
3D Value noise combined with Fractal Browian Motion

Quilez, Inigo "value Noise Article", available at https://iquilezles.org/articles/morenoise/
Vivo, Patricio Gonzalez and Jen Lowe. _The_Book_of_Shaders_. available at https://thebookofshaders.com/
*/

#ifndef _noise_h_
#define _noise_h_

#include <cstdint>
#include <SFML/System/Vector3.hpp>

class noise
{
public:
  noise(float_t a = 0.5f, float_t f = 2.5f);
  ~noise();

  float_t  fbm3D(const sf::Vector3f& p);
  float_t  fbm3D(const sf::Vector3f& p, uint32_t seed);

private:
  float_t hash3D(float_t, float_t, float_t);
  float_t hash3D(float x, float y, float z, uint32_t seed);
  float_t noise3D(const sf::Vector3f& p);
  float_t noise3D(const sf::Vector3f& p, uint32_t send);

  float   m_amp;
  float   m_freq;

};


#endif

