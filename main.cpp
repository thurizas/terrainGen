#include <SFML/Graphics.hpp>
#include <algorithm>
#include <string>
#include <vector>
#include <random>
#include <cmath>
#include <cctype>



#include "constants.h"
#include "console.h"
#include "logger.h"
#include "tectonics.h"
#include "tessellation.h"
#include "rectTess.h"
#include "projection.h"
#include "equalEarthProj.h"
#include "Mollweide.h"
#include "icosahedralProj.h"

#include "dxfExporter.h"

#ifdef __WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "XGetopt.h"
#else
#include <unistd.h>
#endif

#include <iostream>

//void buildGradicule(gradicule*, std::vector<sf::VertexArray>*);
bool isInteger(const char* bp);
void showVersion(const char*);
void showHelp(const char*);

enum projType:int16_t {UNDEFINED=-1, EQUALEARTH = 1, MOLLWEIDE = 2, ICOSAHEDRON=3};
enum tessType :int8_t { TESS_UNDEFINED = -1, TESS_RECT = 1 };

int main(int argc, char** argv)
{
	uint8_t   dbgLevel = CLogger::level::WARNING;
	uint8_t   cntPlates = NUM_PLATES;
	uint32_t  winWidth = WIDTH;
	uint32_t  winHeight = HEIGHT;
	int32_t   gridW = GRID_W;
	int32_t   gridH = GRID_H;
	int32_t   gradSegments = 12;
	int32_t   gradSlices = 12;
	int32_t   exportInterval = 100;
	uint32_t  seed = 0xFFFFFFFF;
	projType  proj = projType::EQUALEARTH;
	tessType  tess = tessType::TESS_RECT;
	bool      viewPlates = true;
	bool      drawGradicule = true;
	bool      isPaused = false;
	bool      stepOnce = false;
	bool      drawPlateBorders = true;
	bool      exportDxf = false;
	bool      periodicExportDxf = false;

	int choice = -1;
	int ret = EXIT_SUCCESS;

	allocConsole();

	while (-1 != (choice = getopt(argc, argv, "de:gn:pP:s:t:vh")))
	{
		switch (choice)
		{
		case 'd':                           // set debug level
			dbgLevel--;
			if (dbgLevel < CLogger::level::INFO) dbgLevel = CLogger::level::INFO;
			break;

		case 'e':
		{
			if (isInteger(optarg))
				exportInterval = atoi(optarg);
			periodicExportDxf = true;
		}
		break;

		case 'n':
			if (isInteger(optarg))
			{
				cntPlates = atoi(optarg);
				// TODO : bounds check cntPlates  clamp between 4 and 50
			}
			break;

		case 'p':                           // toggle view plates
			viewPlates = !viewPlates;
			break;

		case 'P':                           // select projection
		{
			std::string projName = std::string(optarg);
			std::transform(projName.begin(), projName.end(), projName.begin(), [](uint8_t ch) { return std::tolower(ch);});
			if(projName == "equalearth") {	proj = projType::EQUALEARTH;}
			else if(projName == "mollweide") {proj = projType::MOLLWEIDE;}
			else if (projName == "icosahedron") { proj = projType::ICOSAHEDRON; }
			else { proj = projType::UNDEFINED; }
		}
		break;		
	
		case 'g':                           // toggle draw gradicule
			drawGradicule = !drawGradicule;
			break;

		case 'v':
			showVersion(argv[0]);
			return(ret);

		case 's' :
			if(isInteger(optarg))
				seed = atoi(optarg);
			break;

		case 't':
		{
			std::string tessName = std::string(optarg);
			std::transform(tessName.begin(), tessName.end(), tessName.begin(), [](uint8_t ch) {return std::tolower(ch); });
			if (tessName == "rect" || tessName == "rectangular") { tess = TESS_RECT; }
		}

		case '?':
			std::cout << "Unknown command line option " << optarg[optind] << std::endl;
			[[fallthrough]];
		case 'h':
			showHelp(argv[0]);
			return (ret);
		}
	}

	if (tess == tessType::TESS_UNDEFINED)
	{
		std::cerr << "Unknown tessellation type specified." << std::endl;
		showHelp(argv[0]);
		return EXIT_FAILURE;
	}

	CLogger* pLogger = CLogger::getInstance();
	pLogger->regOutDevice(cmdLine, cmdColorOut);
	pLogger->setLevel(CLogger::level::INFO);
	pLogger->outMsg(cmdLine, CLogger::level::SUCCESS, "initialized logging engine");

	std::random_device rd;
	std::mt19937       gen;
	if(seed != 0xFFFFFFFF)    // use provided seed
		gen.seed(seed);
	else
		gen.seed(rd());       // use the random device to get a seed.

	projection* pproj = nullptr;
	tessellation* ptess = nullptr;
	// setup projection we are using...
	switch (proj)
	{
		case projType::EQUALEARTH: pproj = new equalEarthProj(winWidth, winHeight, gradSlices, gradSegments); break;
		case projType::MOLLWEIDE: pproj = new MollweideProj(winWidth, winHeight, gradSlices, gradSegments/*, 170*/); break;  // TODO : 170 determinded emperically so both projections are ~same size, need a better way
		case projType::ICOSAHEDRON: pproj = new icosahedralProj(winWidth, winHeight, gradSlices, gradSegments); break;
	} 

	// setup tessellation of a sphere to use...
	switch (tess)
	{
		case tessType::TESS_RECT:
			ptess = new rectTess(gridW, gridH);
			break;

		default:
			std::cerr << "Unknown tessellation type" << std::endl;
			return EXIT_FAILURE;
	}

	// TODO : modify so window title shows correct projection type
	std::string winTitle = "Spherical Tectonics (" + pproj->getName() + ")";
	sf::RenderWindow window(sf::VideoMode({winWidth, winHeight}), winTitle);
	window.setFramerateLimit(60);

	// (1) create and initialize tectonic plates
	//tectonics         tecPlates(cntPlates, gridW, gridH, &gen);
	tectonics           tecPlates(cntPlates, ptess, &gen);

	// (2) set up plate boundary data structure
	sf::VertexArray plateBorders(sf::PrimitiveType::Lines);
	sf::VertexArray cratonBorders(sf::PrimitiveType::Lines);
	std::vector<struct LineSeg> coastlines;
	std::vector<struct Face3D> elevationFaces;

	// (3) set up gradicule 

	// (4) set up tectonic grid of triangles
	int32_t totalCells = ptess->getCellCount();
	sf::VertexArray vertexArray(sf::PrimitiveType::Triangles);
	//vertexArray.resize(gridW * gridH * 6);
	vertexArray.resize(totalCells * 6);

	// (5) set up display font
	sf::Font hudFont;
	if (!hudFont.openFromFile(R"(C:\Users\geohu\AppData\Local\Microsoft\Windows\Fonts\intelone-mono-font-family-regular.ttf)")) 
	{
		CLogger::getInstance()->outMsg(0, CLogger::level::ERR, "failed to load HUD font");
	}

	sf::Text timeText(hudFont);
	timeText.setCharacterSize(12);
	timeText.setFillColor(sf::Color(220, 225, 235));

	// (6) set of clock for independent timing of tectonics
	sf::Clock simClock;
	float_t accumulatorSec = 0.0f;
	constexpr float_t FIXED_STEP_SEC = 1.0f / 30.0f;                 // 30 geological ticks per second
	constexpr float_t MAX_FRAME_DT = 0.25f;                          // clamp to avoid 'spiral of death' on window drag
	int32_t  lastExport = 0;

	// start graphics loop....
	bool once = true;
	while (window.isOpen())
	{
		float_t frameDt = std::min(simClock.restart().asSeconds(), MAX_FRAME_DT);
		plateBorders.clear();                                                      // clear borders from last time step
		cratonBorders.clear();
		coastlines.clear();

		sf::Color borderColor(255, 255, 255, 180);                                 // semi-transparent white lines
		sf::Color cratonOutlineColor(255, 220, 90, 220);                           // gold/amber outline for craton

		// handle any windowing events
		while (const auto event = window.pollEvent())
		{
			if (event->is<sf::Event::Closed>()) window.close();
			if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
			{
				if (keyPressed->code == sf::Keyboard::Key::Space) { viewPlates = !viewPlates; }
				else if (keyPressed->code == sf::Keyboard::Key::G) { drawGradicule = !drawGradicule; }
				else if (keyPressed->code == sf::Keyboard::Key::P) { isPaused = !isPaused; }
				else if (keyPressed->code == sf::Keyboard::Key::S ||
					(keyPressed->code == sf::Keyboard::Key::Right))
				{
					isPaused = true;
					stepOnce = true;
				}
				else if (keyPressed->code == sf::Keyboard::Key::B) { drawPlateBorders = !drawPlateBorders; }
				else if (keyPressed->code == sf::Keyboard::Key::E) { exportDxf = !exportDxf; }
				else if (keyPressed->code == sf::Keyboard::Key::Escape) window.close();
				//if (keyPressed->code == sf::Keyboard::Key::R)
				//{
				//	grid.assign(GRID_W * GRID_H, Cell{});
				//	initializeTectonics();
				//}
			}
			if (const auto* resized = event->getIf<sf::Event::Resized>())
			{
				sf::FloatRect visibleArea({ 0,0 }, { static_cast<float_t>(resized->size.x), static_cast<float_t>(resized->size.y) });
				window.setView(sf::View(visibleArea));

				pproj->setWindowSize(resized->size.x, resized->size.y);
			}
		}

		if (isPaused)
		{
			if (stepOnce)
			{
				tecPlates.updateState(tecPlates.getDeltaTime());
				stepOnce = false;
			}
		}
		else
		{
			accumulatorSec += frameDt;
			while (accumulatorSec >= FIXED_STEP_SEC)
			{
				tecPlates.updateState(tecPlates.getDeltaTime());
				accumulatorSec -= FIXED_STEP_SEC;
			}
		}


		// populate projected coordinate models
		//for (int32_t y = 0; y < gridH; y++)
		//{
		//	for (int32_t x = 0; x < gridW; x++)
		//	{
		//		int32_t ndx = y * gridW + x;
		//		cell c = tecPlates.getCell(ndx);

		//		sf::Color cellColor = sf::Color::Transparent;

		//		if (c.plateId != 0xFF)
		//		{
		//			if (viewPlates)
		//			{
		//				cellColor = tecPlates.getPlateColor(c.plateId);  
		//				if (c.isCraton)                                                   // lighten cell color if it part of a craton
		//				{
		//					cellColor.r = static_cast<uint8_t>(std::min(255, cellColor.r + 45));
		//					cellColor.g = static_cast<uint8_t>(std::min(255, cellColor.g + 45));
		//					cellColor.b = static_cast<uint8_t>(std::min(255, cellColor.b + 45));
		//				}
		//			}
		//			else
		//			{
		//				if (c.elevation < -0.1f) cellColor = sf::Color(12, 24, 82);         // Trench
		//				else if (c.elevation < 0.0f) cellColor = sf::Color(32, 80, 168);    // Ocean Shelf
		//				else if (c.elevation < 0.25f) cellColor = sf::Color(55, 125, 55);   // Plains
		//				else if (c.elevation < 0.60f) cellColor = sf::Color(115, 85, 55);   // Mountains
		//				else                          cellColor = sf::Color(240, 240, 245); // Glaciers
		//			}
		//		}

		//		// compute bounding corners
		//		float_t dLon = 2.0f * PI / gridW;
		//		float_t dLat = PI / gridH;

		//		float lonLeft = c.lon;
		//		float lonRight = (x == gridW - 1) ? PI : std::min(static_cast<float_t>(PI), c.lon + dLon);
		//		float latTop = c.lat;
		//		float latBot = (y == gridH - 1) ? (-PI * 0.5f) : std::max(static_cast<float_t>(-PI) * 0.5f, c.lat - dLat);


		//		auto c0 = pproj->convert(latTop, lonLeft);
		//		auto c1 = pproj->convert(latTop, lonRight);
		//		auto c2 = pproj->convert(latBot, lonLeft);
		//		auto c3 = pproj->convert(latBot, lonRight);

		//		sf::Vector2f p0 = { static_cast<float_t>(c0.first), static_cast<float_t>(c0.second) };
		//		sf::Vector2f p1 = { static_cast<float_t>(c1.first), static_cast<float_t>(c1.second) };
		//		sf::Vector2f p2 = { static_cast<float_t>(c2.first), static_cast<float_t>(c2.second) };
		//		sf::Vector2f p3 = { static_cast<float_t>(c3.first), static_cast<float_t>(c3.second) };
		//		
		//		int vertexNdx = ndx * 6;
		//		//// set up vertex array, CCW winding order
		//		vertexArray[vertexNdx + 0] = sf::Vertex{ p0, cellColor };
		//		vertexArray[vertexNdx + 1] = sf::Vertex{ p1, cellColor };
		//		vertexArray[vertexNdx + 2] = sf::Vertex{ p2, cellColor };
		//		vertexArray[vertexNdx + 3] = sf::Vertex{ p1, cellColor };
		//		vertexArray[vertexNdx + 4] = sf::Vertex{ p3, cellColor };
		//		vertexArray[vertexNdx + 5] = sf::Vertex{ p2, cellColor };

		//		// construct plate border (skip wrapping across the \pm 180 antimeridian
		//		if (x + 1 < gridW)
		//		{
		//			cell rightCell = tecPlates.getCell(y * gridW + (x + 1));
		//			if (c.plateId != rightCell.plateId)
		//			{
		//				plateBorders.append(sf::Vertex{ p1, borderColor });
		//				plateBorders.append(sf::Vertex{ p3, borderColor });
		//			}
		//			
		//			if (c.isCraton != rightCell.isCraton)
		//			{
		//				cratonBorders.append(sf::Vertex{ p1, cratonOutlineColor });
		//				cratonBorders.append(sf::Vertex{ p3, cratonOutlineColor });
		//			}

		//			if ((c.elevation >= 0.0f) != (rightCell.elevation >= 0.0f))
		//			{
		//				coastlines.push_back({ p1, p3, "COASTLINES", 4 });
		//			}
		//		}

		//		if (y + 1 < gridH)
		//		{
		//			cell bottomCell = tecPlates.getCell((y + 1) * gridW + x);
		//			if (c.plateId != bottomCell.plateId)
		//			{
		//				plateBorders.append(sf::Vertex{ p2, borderColor });
		//				plateBorders.append(sf::Vertex{ p3, borderColor });
		//			}
		//			
		//			if (c.isCraton != bottomCell.isCraton)
		//			{
		//				cratonBorders.append(sf::Vertex{ p2, cratonOutlineColor });
		//				cratonBorders.append(sf::Vertex{ p3, cratonOutlineColor });
		//			}

		//			if ((c.elevation >= 0.0f) != (bottomCell.elevation >= 0.0f))
		//			{
		//				coastlines.push_back({ p2, p3, "COASTLINES", 4 });
		//			}

		//			if (exportDxf && c.plateId != 0xFF)
		//			{
		//				int aci = (c.elevation < 0.0f) ? 5 : (c.elevation < 0.25f ? 3 : 1);
		//				elevationFaces.push_back({ p0, p1, p2, p3, c.elevation, "ELEVATION_MESH", aci });
		//			}
		//		}
		//	}
		//}

		for (int32_t ndx = 0; ndx < totalCells; ndx++)
		{
			cell c = tecPlates.getCell(ndx);
			sf::Color cellColor = sf::Color::Transparent;
		
			if (c.plateId != 0xFF)
			{
				if (viewPlates)
				{
					cellColor = tecPlates.getPlateColor(c.plateId);
					if (c.isCraton)
					{
						cellColor.r = static_cast<uint8_t>(std::min(255, cellColor.r + 45));
						cellColor.g = static_cast<uint8_t>(std::min(255, cellColor.g + 45));
						cellColor.b = static_cast<uint8_t>(std::min(255, cellColor.b + 45));
					}
				}
				else
				{
					if (c.elevation < -0.1f)      cellColor = sf::Color(12, 24, 82);    // Trench
					else if (c.elevation < 0.0f)  cellColor = sf::Color(32, 80, 168);   // Ocean Shelf
					else if (c.elevation < 0.25f) cellColor = sf::Color(55, 125, 55);   // Plains
					else if (c.elevation < 0.60f) cellColor = sf::Color(115, 85, 55);   // Mountains
					else                          cellColor = sf::Color(240, 240, 245); // Glaciers
				}
			}
		
			std::pair<double_t, double_t> c0, c1, c2, c3;
			int32_t rightIdx = -1;
			int32_t bottomIdx = -1;
			ptess->getCellRenderBounds(ndx, c, c0, c1, c2, c3, rightIdx, bottomIdx);
		
			auto p0d = pproj->convert(c0.first, c0.second);
			auto p1d = pproj->convert(c1.first, c1.second);
			auto p2d = pproj->convert(c2.first, c2.second);
			auto p3d = pproj->convert(c3.first, c3.second);
		
			sf::Vector2f p0 = { static_cast<float_t>(p0d.first), static_cast<float_t>(p0d.second) };
			sf::Vector2f p1 = { static_cast<float_t>(p1d.first), static_cast<float_t>(p1d.second) };
			sf::Vector2f p2 = { static_cast<float_t>(p2d.first), static_cast<float_t>(p2d.second) };
			sf::Vector2f p3 = { static_cast<float_t>(p3d.first), static_cast<float_t>(p3d.second) };
		
			int vertexNdx = ndx * 6;
			vertexArray[vertexNdx + 0] = sf::Vertex{ p0, cellColor };
			vertexArray[vertexNdx + 1] = sf::Vertex{ p1, cellColor };
			vertexArray[vertexNdx + 2] = sf::Vertex{ p2, cellColor };
			vertexArray[vertexNdx + 3] = sf::Vertex{ p1, cellColor };
			vertexArray[vertexNdx + 4] = sf::Vertex{ p3, cellColor };
			vertexArray[vertexNdx + 5] = sf::Vertex{ p2, cellColor };
		
			if (rightIdx >= 0)
			{
				cell rightCell = tecPlates.getCell(rightIdx);
				if (c.plateId != rightCell.plateId)
				{
					plateBorders.append(sf::Vertex{ p1, borderColor });
					plateBorders.append(sf::Vertex{ p3, borderColor });
				}
				if (c.isCraton != rightCell.isCraton)
				{
					cratonBorders.append(sf::Vertex{ p1, cratonOutlineColor });
					cratonBorders.append(sf::Vertex{ p3, cratonOutlineColor });
				}
				if ((c.elevation >= 0.0f) != (rightCell.elevation >= 0.0f))
				{
					coastlines.push_back({ p1, p3, "COASTLINES", 4 });
				}
			}
		
			if (bottomIdx >= 0)
			{
				cell bottomCell = tecPlates.getCell(bottomIdx);
				if (c.plateId != bottomCell.plateId)
				{
					plateBorders.append(sf::Vertex{ p2, borderColor });
					plateBorders.append(sf::Vertex{ p3, borderColor });
				}
				if (c.isCraton != bottomCell.isCraton)
				{
					cratonBorders.append(sf::Vertex{ p2, cratonOutlineColor });
					cratonBorders.append(sf::Vertex{ p3, cratonOutlineColor });
				}
				if ((c.elevation >= 0.0f) != (bottomCell.elevation >= 0.0f))
				{
					coastlines.push_back({ p2, p3, "COASTLINES", 4 });
				}
				if (exportDxf && c.plateId != 0xFF)
				{
					int aci = (c.elevation < 0.0f) ? 5 : (c.elevation < 0.25f ? 3 : 1);
					elevationFaces.push_back({ p0, p1, p2, p3, c.elevation, "ELEVATION_MESH", aci });
				}
			}
		}

		// set up status string
		char timeBuf[64];
		std::snprintf(timeBuf, sizeof(timeBuf), "Elapsed:%.1f Myr [%s]", tecPlates.getElapsedTime(),
			            (isPaused ? "PAUSED - S: step | P: resume" : "RUNNING - P: pause"));
		timeText.setString(timeBuf);

		sf::FloatRect bounds = timeText.getLocalBounds();
		float_t padding = 12.0f;
		timeText.setPosition({ padding - bounds.position.x,
			static_cast<float_t>(window.getSize().y) - bounds.size.y - bounds.position.y - padding });

		if (exportDxf || (periodicExportDxf && (tecPlates.getElapsedTime() >= lastExport + exportInterval)))
		{
			std::string fileName = "tectonics_" + std::to_string(static_cast<int>(tecPlates.getElapsedTime())) + "Ma.dxf";
			float_t curHeight = static_cast<float_t>(window.getSize().y);
			dxfExporter  exporter(fileName, curHeight);
			// TODO need to convert sf::VextexArray (pproj->getGradiculeLine) into std::vector<VertexArray>
			if (exporter.exportMap(plateBorders, cratonBorders, coastlines, {}, elevationFaces))
			{
				CLogger::getInstance()->outMsg(0, CLogger::level::SUCCESS, "[+] Exported DXF File %s", fileName.c_str());
			}
			if (exportDxf) exportDxf = false;
			if (tecPlates.getElapsedTime() >= lastExport + exportInterval) lastExport += exportInterval;
		}


		window.clear(sf::Color(10, 12, 18));
		window.draw(vertexArray);                             // Z-order is determined by order of drawing
		if (drawPlateBorders) window.draw(cratonBorders);
		if (drawPlateBorders) window.draw(plateBorders);
		if (drawGradicule)
		{
			for (auto va : pproj->getGradicule())
			{
				window.draw(va);
			}
		}
		window.draw(timeText);
		window.display();
	}

 	return ret;
}


/**********************************************************************************************************************
 * Function: isInteger
 *
 * Abstract:
 *
 * Input   :
 *
 * Returns :
 *
 * Written : Nov 2026(gkhuber)
 *********************************************************************************************************************/
bool isInteger(const char * bp)
{
	const char* ep = bp + strlen(bp);
	return ep == std::find_if(bp, ep, [](char ch) {return !std::isdigit(ch); });
}


/**********************************************************************************************************************
 * Function: buildGradicule
 * 
 * Abstract:
 *
 * Input   :
 *
 * Returns :
 *
 * Written : Nov 2026(gkhuber)
 *********************************************************************************************************************/
//void buildGradicule(gradicule* pgrad, std::vector<sf::VertexArray>* pva)
//{
//
//	int cntLatLines = 180.0f / pgrad->slices() + 1.0;
//	int cntLonLines = 360.0f / pgrad->segments();
//	sf::Color lineColor = sf::Color::Yellow;
//
//
//	// build horizontal lines.
//	for (int32_t row = 0; row < cntLatLines; row++)
//	{
//		sf::VertexArray va(sf::PrimitiveType::LineStrip);
//
//		for (int32_t col = 0; col <= cntLonLines; col++)
//		{
//			int ndx = row * (cntLonLines + 1) + col;
//			auto [x, y] = pgrad->getPoint(ndx);
//			va.append(sf::Vertex{ {static_cast<float_t>(y), static_cast<float_t>(x)}, lineColor });
//		}
//		pva->push_back(va);
//	}
//	// build vertical lines  
//	for (int32_t col = 0; col < cntLonLines + 1; col++)
//	{
//		sf::VertexArray va(sf::PrimitiveType::LineStrip);
//
//		for (int32_t row = 0; row < cntLatLines; row++)
//		{
//			uint32_t ndx = col + row * (cntLonLines + 1);
//			auto [x, y] = pgrad->getPoint(ndx);
//			va.append(sf::Vertex{ {static_cast<float_t>(y), static_cast<float_t>(x)}, lineColor });
//		}
//
//		pva->push_back(va);
//	}
//}


/**********************************************************************************************************************
 * Function: showVersion
 *
 * Abstract: 
 *
 * Input   :
 *
 * Returns :
 *
 * Written : Nov 2026(gkhuber)
 *********************************************************************************************************************/
void showVersion(const char* name)
{
	std::cout << name << " A procedural terrain generator, based on plate tectonics.  Version " << static_cast<int>(MAJOR) << "." << static_cast<int>(MINOR) << "." << static_cast<int>(PATCH) << std::endl;
}


/**********************************************************************************************************************
 * Function: showHelp
 *
 * Abstract:
 *
 * Input   :
 *
 * Returns :
 *
 * Written : Nov 2026(gkhuber)
 *********************************************************************************************************************/
void showHelp(const char* name)
{
	std::cout << name << "A procedural terrain generator, based on plate tectonics.               " << std::endl;
	std::cout << "Usage: " << name << " [options]  \nThe options are:                             " << std::endl;
  std::cout << "d             increase the debug verbosity, can be used multiple times          " << std::endl;
	std::cout << "e <num>       export to a file every num million of years                       " << std::endl;
	std::cout << "g             toggle display of grid (also works during execution)              " << std::endl;
	std::cout << "n <num>       sets the initial number of plates (default is 9)                  " << std::endl;
	std::cout << "p             toggle display of plates (aslo works during execution)            " << std::endl;
	std::cout << "P             sets the projection for the 2D map.  Currently accepts one of:    " << std::endl;
	std::cout << "                  \"equalEath\", \"mollweide\"                                  " << std::endl;
	std::cout << "s <num>       use number as the PRNG engine seed, if not given use a random seed" << std::endl;
	std::cout << "v             displays program version, and then exits                          " << std::endl;
	std::cout << "h             displays a short usage screen (this screen) and then exits        " << std::endl;
}

