#include "dxfExporter.h"

dxfExporter::dxfExporter(std::string& file, float_t h) : m_fileName(file), m_mapHeight(h)
{

}

dxfExporter::~dxfExporter()
{

}


bool dxfExporter::exportMap(
  const sf::VertexArray& plateBorders, const sf::VertexArray& cratonBorders,
  const std::vector<LineSeg>& coastlines, const std::vector<sf::VertexArray>& gradicule,
  const std::vector<Face3D>& elevationFaces)
{
  std::ofstream out(m_fileName);

  if (!out.is_open())
    return false;

  out << std::fixed << std::setprecision(4);

  // 1. HEADER SECTION
  out << "0\nSECTION\n2\nHEADER\n";
  out << "9\n$ACADVER\n1\nAC1009\n"; // R12 ASCII DXF (universally supported by CAD & GIS)
  out << "0\nENDSEC\n";

  // 2. TABLES SECTION (Define Layers)
  out << "0\nSECTION\n2\nTABLES\n";
  out << "0\nTABLE\n2\nLAYER\n70\n5\n";
  writeLayer(out, "PLATE_BORDERS", 7);   // White/Black
  writeLayer(out, "CRATON_BORDERS", 2);  // Yellow/Gold
  writeLayer(out, "COASTLINES", 4);      // Cyan
  writeLayer(out, "GRATICULE", 8);       // Dark Grey
  writeLayer(out, "ELEVATION_MESH", 3);  // Green
  out << "0\nENDTAB\n0\nENDSEC\n";

  // 3. ENTITIES SECTION
  out << "0\nSECTION\n2\nENTITIES\n";

  // Export Plate Borders (VertexArray is pairs of vertices for PrimitiveType::Lines)
  for (std::size_t i = 0; i + 1 < plateBorders.getVertexCount(); i += 2)
  {
    writeLine(out, plateBorders[i].position, plateBorders[i + 1].position, m_mapHeight, "PLATE_BORDERS", 7);
  }

  // Export Craton Borders
  for (std::size_t i = 0; i + 1 < cratonBorders.getVertexCount(); i += 2)
  {
    writeLine(out, cratonBorders[i].position, cratonBorders[i + 1].position, m_mapHeight, "CRATON_BORDERS", 2);
  }

  // Export Vector Coastlines (0.0 elevation contour)
  for (const auto& seg : coastlines)
  {
    writeLine(out, seg.a, seg.b, m_mapHeight, seg.layer, seg.aciColor);
  }

  // Export Graticule Polylines (each sf::VertexArray in gradicule is a LineStrip)
  for (const auto& strip : gradicule)
  {
    if (strip.getVertexCount() >= 2)
      writePolyline(out, strip, m_mapHeight, "GRATICULE", 8);
  }

  // Optional: Export 3DFACE elevation quads (with Z = elevation * scale)
  for (const auto& f : elevationFaces)
  {
    write3DFace(out, f, m_mapHeight);
  }

  out << "0\nENDSEC\n0\nEOF\n";
  return true;
}

void dxfExporter::writeLayer(std::ofstream& out, const std::string& name, int aciColor)
{
  out << "0\nLAYER\n2\n" << name << "\n70\n0\n62\n" << aciColor << "\n6\nCONTINUOUS\n";
}

void dxfExporter::writeLine(std::ofstream& out, sf::Vector2f p1, sf::Vector2f p2, float mapH, const std::string& layer, int color)
{
  out << "0\nLINE\n8\n" << layer << "\n62\n" << color << "\n";
  out << "10\n" << p1.x << "\n20\n" << (mapH - p1.y) << "\n30\n0.0\n";
  out << "11\n" << p2.x << "\n21\n" << (mapH - p2.y) << "\n31\n0.0\n";
}

void dxfExporter::writePolyline(std::ofstream& out, const sf::VertexArray& strip, float mapH, const std::string& layer, int color)
{
  out << "0\nPOLYLINE\n8\n" << layer << "\n62\n" << color << "\n66\n1\n70\n0\n";
  for (std::size_t i = 0; i < strip.getVertexCount(); ++i)
  {
    sf::Vector2f p = strip[i].position;
    out << "0\nVERTEX\n8\n" << layer << "\n";
    out << "10\n" << p.x << "\n20\n" << (mapH - p.y) << "\n30\n0.0\n";
  }
  out << "0\nSEQEND\n";
}

void dxfExporter::write3DFace(std::ofstream& out, const Face3D& f, float mapH)
{
  float z = f.elevation * 50.0f; // Scale Z for 3D CAD relief
  out << "0\n3DFACE\n8\n" << f.layer << "\n62\n" << f.aciColor << "\n";
  out << "10\n" << f.p0.x << "\n20\n" << (mapH - f.p0.y) << "\n30\n" << z << "\n";
  out << "11\n" << f.p1.x << "\n21\n" << (mapH - f.p1.y) << "\n31\n" << z << "\n";
  out << "12\n" << f.p3.x << "\n22\n" << (mapH - f.p3.y) << "\n32\n" << z << "\n";
  out << "13\n" << f.p2.x << "\n23\n" << (mapH - f.p2.y) << "\n33\n" << z << "\n";
}