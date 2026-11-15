#ifndef _dxfexporter_h_
#define _dxfexporter_h_

#include <fstream>
#include <string>
#include <vector>
#include <cstdint>
#include <SFML/Graphics.hpp>

struct LineSeg
{
  sf::Vector2f a;
  sf::Vector2f b;
  std::string layer;
  int aciColor; // AutoCAD Color Index: 1=Red, 2=Yellow, 3=Green, 4=Cyan, 5=Blue, 7=White, 8=Grey
};

struct Face3D
{
  sf::Vector2f p0, p1, p2, p3;
  float elevation;
  std::string layer;
  int aciColor;
};


class dxfExporter
{
public:
  dxfExporter(std::string&, float);
  ~dxfExporter();

  bool exportMap(const sf::VertexArray&, const sf::VertexArray&, const std::vector<LineSeg>&,const std::vector<sf::VertexArray>&, const std::vector<Face3D>& elevationFaces = {});
  
private:
  std::string       m_fileName;
  float_t           m_mapHeight;

  void writeLayer(std::ofstream& out, const std::string& name, int aciColor);
  void writeLine(std::ofstream& out, sf::Vector2f p1, sf::Vector2f p2, float mapH, const std::string& layer, int color);
  static void writePolyline(std::ofstream& out, const sf::VertexArray& strip, float mapH, const std::string& layer, int color);
  static void write3DFace(std::ofstream& out, const Face3D& f, float mapH);
};

#endif

