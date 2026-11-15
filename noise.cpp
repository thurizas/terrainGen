#include "noise.h"

noise::noise(float_t a, float_t f) : m_amp(a), m_freq(f)
{

}

noise::~noise()
{

}

float_t noise::fbm3D(const sf::Vector3f& p)
{
  float_t total = 0.0f;
  float_t amp = m_amp;
  float_t freq = m_freq;

  for (int32_t ndx = 0; ndx < 4; ndx++)
  {
    total += noise3D(p * freq) * amp;
    freq *= 2.05f;
    amp *= 0.5f;
  }
  return total;
}

float_t  noise::fbm3D(const sf::Vector3f& p, uint32_t seed)
{
  float_t total = 0.0f;
  float_t amp = m_amp;
  float_t freq = m_freq;

  for (int32_t ndx = 0; ndx < 4; ndx++)
  {
    total += noise3D(p * freq, seed + static_cast<uint32_t>(ndx)) * amp;
    freq *= 2.05f;
    amp *= 0.5f;
  }
  return total;
}


float_t noise::hash3D(float x, float y, float z)
{
  float_t h = x * 127.1f + y * 311.7f + z * 74.7f;
  return std::sin(h)*43758.5453f - std::floor(std::sin(h) * 43758.5453f);
}

float_t noise::hash3D(float x, float y, float z, uint32_t seed)
{
  uint32_t h = static_cast<uint32_t>(x) * 374761393u
    + static_cast<uint32_t>(y) * 668265263u
    + static_cast<uint32_t>(z) * 2147483647u
    + seed * 1664525u;

  h = (h ^ (h >> 13)) * 1274126177u;
  h ^= (h >> 16);

  // Map 32-bit unsigned int cleanly to [0.0, 1.0]
  return static_cast<float>(h) / static_cast<float>(0xFFFFFFFFu);
}

float_t noise::noise3D(const sf::Vector3f& p)
{
  sf::Vector3f i(std::floor(p.x), std::floor(p.y), std::floor(p.z));
  sf::Vector3f f(p.x - i.x, p.y - i.y, p.z - i.z);
  f.x = f.x * f.x * (3.0f - 2.0f * f.x);
  f.y = f.y * f.y * (3.0f - 2.0f * f.y);
  f.z = f.z * f.z * (3.0f - 2.0f * f.z);

  auto mix = [](float a, float b, float t) { return a + (b - a) * t; };

  float n000 = hash3D(i.x, i.y, i.z);
  float n100 = hash3D(i.x + 1, i.y, i.z);
  float n010 = hash3D(i.x, i.y + 1, i.z);
  float n110 = hash3D(i.x + 1, i.y + 1, i.z);
  float n001 = hash3D(i.x, i.y, i.z + 1);
  float n101 = hash3D(i.x + 1, i.y, i.z + 1);
  float n011 = hash3D(i.x, i.y + 1, i.z + 1);
  float n111 = hash3D(i.x + 1, i.y + 1, i.z + 1);

  float nx00 = mix(n000, n100, f.x);
  float nx10 = mix(n010, n110, f.x);
  float nx01 = mix(n001, n101, f.x);
  float nx11 = mix(n011, n111, f.x);

  return mix(mix(nx00, nx10, f.y), mix(nx01, nx11, f.y), f.z) * 2.0f - 1.0f;
}

float_t noise::noise3D(const sf::Vector3f& p, uint32_t seed)
{

  int ix = static_cast<int>(std::floor(p.x));
  int iy = static_cast<int>(std::floor(p.y));
  int iz = static_cast<int>(std::floor(p.z));

  float fx = p.x - ix;
  float fy = p.y - iy;
  float fz = p.z - iz;

  fx = fx * fx * (3.0f - 2.0f * fx);
  fy = fy * fy * (3.0f - 2.0f * fy);
  fz = fz * fz * (3.0f - 2.0f * fz);

  auto mix = [](float a, float b, float t) { return a + (b - a) * t; };

  float nx00 = mix(hash3D(ix, iy, iz, seed), hash3D(ix + 1, iy, iz, seed), fx);
  float nx10 = mix(hash3D(ix, iy + 1, iz, seed), hash3D(ix + 1, iy + 1, iz, seed), fx);
  float nx01 = mix(hash3D(ix, iy, iz + 1, seed), hash3D(ix + 1, iy, iz + 1, seed), fx);
  float nx11 = mix(hash3D(ix, iy + 1, iz + 1, seed), hash3D(ix + 1, iy + 1, iz + 1, seed), fx);

  return mix(mix(nx00, nx10, fy), mix(nx01, nx11, fy), fz) * 2.0f - 1.0f;
}
