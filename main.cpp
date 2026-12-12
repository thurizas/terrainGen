#include <SFML/Graphics.hpp>
#include <algorithm>
#include <string>
#include <vector>
#include <random>
#include <optional>
#include <cmath>
#include <cctype>
#include <cstring>

#include "constants.h"
#include "console.h"
#include "logger.h"
#include "tectonics.h"
#include "tessellation.h"
#include "rectTess.h"
#include "icosaTess.h"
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

std::pair<std::string, std::optional<int32_t>>  parseCmdOption(std::string);
bool isInteger(const char* bp);
void showVersion(const char*);
void showHelp(const char*);

enum projType:int16_t {UNDEFINED=-1, EQUALEARTH = 1, MOLLWEIDE = 2, ICOSAHEDRON=3};
enum tessType :int8_t { TESS_UNDEFINED = -1, TESS_RECT = 1, TESS_ICOS = 2 };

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
	int32_t   icosSubdivision = 5;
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
			else 
			{ 
				proj = projType::UNDEFINED; 
				std::cout << "unknown or unsupported projection type: " << projName << std::endl;
			}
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
			std::pair<std::string, std::optional<int32_t>> retPair = parseCmdOption(optarg);
			std::string tessName = retPair.first;
			std::transform(tessName.begin(), tessName.end(), tessName.begin(), [](uint8_t ch) {return std::tolower(ch); });

			if (std::nullopt != retPair.second)
			{
				if ((tessName == "icos") || (tessName == "icosahedral"))
				{
					icosSubdivision = retPair.second.value();
				}
				else
				{
					std::cout << "argument to tessellation type: " << tessName << " ignored" << std::endl;
				}
			}

			if (tessName == "rect" || tessName == "rectangular") { tess = TESS_RECT; }
			if ((tessName == "icos") || (tessName == "icosahedral")) { tess = TESS_ICOS; }
		}
		break;

		case '?':
			std::cout << "Unknown command line option " << optarg[optind] << std::endl;
			[[fallthrough]];
		case 'h':
			showHelp(argv[0]);
			return (ret);
		}
	}

	// make sure we have a valid tessellation method and a valid projection
	if (tess == tessType::TESS_UNDEFINED)
	{
		std::cerr << "Unknown tessellation type specified." << std::endl;
		showHelp(argv[0]);
		return EXIT_FAILURE;
	}

	if (proj == projType::UNDEFINED)
	{
		std::cerr << "Unknown projection type specified." << std::endl;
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
		case projType::UNDEFINED: std::cerr << "unknown projection type" << "\n"; exit(EXIT_FAILURE);
	} 

	// setup tessellation of a sphere to use...
	switch (tess)
	{
		case tessType::TESS_RECT:
			ptess = new rectTess(gridW, gridH);
			break;

		case tessType::TESS_ICOS:
			ptess = new icosaTess(icosSubdivision);
			break;

		default:
			std::cerr << "Unknown tessellation type" << std::endl;
			return EXIT_FAILURE;
	}

	
	std::string winTitle = "Spherical Tectonics (" + pproj->getName() + ")";
	sf::RenderWindow window(sf::VideoMode({winWidth, winHeight}), winTitle);
	window.setFramerateLimit(60);

	// (1) create and initialize tectonic plates
	tectonics           tecPlates(cntPlates, ptess, &gen);

	// (2) set up plate boundary data structure
	sf::VertexArray plateBorders(sf::PrimitiveType::Lines);
	sf::VertexArray cratonBorders(sf::PrimitiveType::Lines);
	std::vector<struct LineSeg> coastlines;
	std::vector<struct Face3D> elevationFaces;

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
		bool meshDirty = true;
		float_t frameDt = std::min(simClock.restart().asSeconds(), MAX_FRAME_DT);
		plateBorders.clear();                                                      // clear borders from last time step
		cratonBorders.clear();
		coastlines.clear();
		elevationFaces.clear();

		bool doExportThisFrame = exportDxf || (periodicExportDxf && (tecPlates.getElapsedTime() >= lastExport + exportInterval));
		if (doExportThisFrame) meshDirty = true;

		sf::Color borderColor(255, 255, 255, 180);                                 // semi-transparent white lines
		sf::Color cratonOutlineColor(255, 220, 90, 220);                           // gold/amber outline for craton

		// handle any windowing events
		while (const auto event = window.pollEvent())
		{
			if (event->is<sf::Event::Closed>()) window.close();
			if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
			{
				if (keyPressed->code == sf::Keyboard::Key::Space) { viewPlates = !viewPlates; meshDirty = true; }
				else if (keyPressed->code == sf::Keyboard::Key::G) { drawGradicule = !drawGradicule; }
				else if (keyPressed->code == sf::Keyboard::Key::P) { isPaused = !isPaused; }
				else if (keyPressed->code == sf::Keyboard::Key::S ||
					(keyPressed->code == sf::Keyboard::Key::Right))
				{
					isPaused = true;
					stepOnce = true;
				}
				else if (keyPressed->code == sf::Keyboard::Key::B) { drawPlateBorders = !drawPlateBorders; }
				else if (keyPressed->code == sf::Keyboard::Key::E) { exportDxf = !exportDxf; meshDirty = true; }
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
				meshDirty = true;
			}
		}

		if (isPaused)
		{
			if (stepOnce)
			{
				tecPlates.updateState(tecPlates.getDeltaTime());
				stepOnce = false;
				meshDirty = true;
			}
		}
		else
		{
			accumulatorSec += frameDt;
			while (accumulatorSec >= FIXED_STEP_SEC)
			{
				tecPlates.updateState(tecPlates.getDeltaTime());
				accumulatorSec -= FIXED_STEP_SEC;
				meshDirty = true;
			}
		}

		//sf::VertexArray vertexArray(sf::PrimitiveType::Triangles);
		std::vector<std::pair<double_t, double_t>> polyVerts;
		std::vector<sf::Vector2f> screenPts;
		std::vector<cellEdge> uniqueEdges;

		// Inside the render loop:
		if (meshDirty)
		{
			plateBorders.clear();
			cratonBorders.clear();
			coastlines.clear();
			elevationFaces.clear();
			vertexArray.clear();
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
					//  c.elevation <= -0.4;          #053061 (5,48,97)      // trench
					//  -0.4 < c.elevation <= -0.3    #2166ac (33,102,173)   // deep ocean
					//  -0.3 < c.elevation <= -0.2    #4393c3 (67,147,195)   // ocean
					//  -0.2 < c.elevation <= -0.1    #92c5de (146,197,222)
					//  -0.1 < c.elevation <= 0.0     #91e5f0 (209,229,240)  // shallow ocean
					//  0.0  < c.elevation <= 0.10    #e6f5d0 (230,245,208)  // coastal
					//  0.10 < c.elevation <= 0.15    #b8e186 (184,225,134)  // lowlands
					//  0.15 < c.elevation <= 0.25    #7fbc41 (127,188,65)   // planes
					//  0.25 < c.elevation <= 0.35    #499221 (77,146,33)    // piedmont
					//  0.35 < c.elevation <= 0.45    #276419 (39,100,25)    // hills
					//  0.45 < c.elevation <= 0.55    #f6e8c3 (246,232,195)  // rolling hills
					//  0.55 < c.elevation <= 0.65    #dfc27d (223,194,125)  // foot hills
					//  0.65 < c.elevation <= 0.75    #bf812d (191,129,45)   // low mountains
					//  0.75 < c.elevation <= 0.85    #8c510a (140,81,10)    // mountains
					//  0.85 < c.elevation <= 0.95    #543005 (84,48,5)      // high mountains
					//  0.95 < c.elevation            #f5f5f5 (245,245,245)  // snow covered    

					if(c.elevation <= -0.4) cellColor = sf::Color(5,48,97);
					else if(( -0.4 < c.elevation) && (c.elevation <= -0.3)) cellColor = sf::Color(33,102,173) ;
					else if((-0.3 < c.elevation) && (c.elevation <= -0.2)) cellColor = sf::Color(67,147,195) ;
					else if((-0.2 < c.elevation) && (c.elevation <= -0.1)) cellColor = sf::Color(146,197,222);
					else if((-0.1 < c.elevation) && (c.elevation <= 0.0)) cellColor = sf::Color(209,229,240);
					else if((0.0 < c.elevation) && (c.elevation <= 0.10)) cellColor = sf::Color(230,245,208);
					else if((0.10 < c.elevation) && (c.elevation <= 0.13)) cellColor = sf::Color(184,225,134);
					else if((0.13 < c.elevation) && (c.elevation <= 0.26)) cellColor = sf::Color(127,188,65) ;
					else if((0.26 < c.elevation) && (c.elevation <= 0.39)) cellColor = sf::Color(77,146,33)  ;
					else if((0.39 < c.elevation) && (c.elevation <= 0.52)) cellColor = sf::Color(39,100,25)  ;
					else if((0.52 < c.elevation) && (c.elevation <= 0.65)) cellColor = sf::Color(246,232,195);
					else if((0.65 < c.elevation) && (c.elevation <= 0.68)) cellColor = sf::Color(223,194,125);
					else if((0.68 < c.elevation) && (c.elevation <= 0.75)) cellColor = sf::Color(191,129,45) ;
					else if((0.75 < c.elevation) && (c.elevation <= 0.85)) cellColor = sf::Color(140,81,10)  ;
					else if((0.85 < c.elevation) && (c.elevation <= 0.98)) cellColor = sf::Color(84,48,5)    ;
					else  cellColor = sf::Color(245,245,245);
				}
			}

			int32_t faceHint = ptess->getCellFaceHint(ndx);
			ptess->getCellPolygon(ndx, polyVerts);

			// Project (and clip if on an interrupted projection) the cell polygon
			auto clippedPolys = pproj->projectPolygon(polyVerts, faceHint);
			for (const auto& screenPts : clippedPolys)
			{
				for (size_t k = 1; k + 1 < screenPts.size(); ++k)
				{
					vertexArray.append(sf::Vertex{ screenPts[0], cellColor});
					vertexArray.append(sf::Vertex{ screenPts[k], cellColor });
					vertexArray.append(sf::Vertex{ screenPts[k + 1], cellColor });

					if (doExportThisFrame && c.plateId != 0xFF)
					{
						int aci = 5;
						if (c.elevation >= 0.60f)      aci = 7;
						else if (c.elevation >= 0.25f) aci = 2;
						else if (c.elevation >= 0.0f)  aci = 3;

						elevationFaces.push_back({
							screenPts[0],
							screenPts[k],
							screenPts[k + 1],
							screenPts[k + 1], // Duplicate 4th vertex for triangular 3DFACE in R12 DXF
							c.elevation,"ELEVATION_MESH",aci});
					}  // end if
				} // end for
			} // end for

			// Draw shared cell borders (plate boundaries, cratons, coastlines)
			ptess->getCellUniqueEdges(ndx, uniqueEdges);
			for (const auto& edge : uniqueEdges)
			{
				cell nCell = tecPlates.getCell(edge.neighborIdx);
				bool diffPlate = (c.plateId != nCell.plateId);
				bool diffCraton = (c.isCraton != nCell.isCraton);
				bool diffCoast = ((c.elevation >= 0.0f) != (nCell.elevation >= 0.0f));

				if (!diffPlate && !diffCraton && !diffCoast)
					continue;

				auto segs = pproj->projectSegment(edge.v0, edge.v1, faceHint);
				for (const auto& [e0, e1] : segs)
				{
					if (diffPlate)
					{
						plateBorders.append(sf::Vertex{ e0, borderColor });
						plateBorders.append(sf::Vertex{ e1, borderColor });
					}
					if (diffCraton)
					{
						cratonBorders.append(sf::Vertex{ e0, cratonOutlineColor });
						cratonBorders.append(sf::Vertex{ e1, cratonOutlineColor });
					}
					if (diffCoast)
					{
						coastlines.push_back({ e0, e1, "COASTLINES", 4 });
					}
				}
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

		if (doExportThisFrame)
		{
			// Include icosahedral net outline lines (if present) on the GRATICULE layer
			sf::VertexArray netLines = pproj->getGradiculeLine();
			for (std::size_t i = 0; i + 1 < netLines.getVertexCount(); i += 2)
			{
				coastlines.push_back({ netLines[i].position, netLines[i + 1].position, "GRATICULE", 8 });
			}

			std::string fileName = "tectonics_" + std::to_string(static_cast<int>(tecPlates.getElapsedTime())) + "Ma.dxf";
			float_t curHeight = static_cast<float_t>(window.getSize().y);
			dxfExporter exporter(fileName, curHeight);
			if (exporter.exportMap(plateBorders, cratonBorders, coastlines, pproj->getGradicule(), elevationFaces))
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
			for (auto& va : pproj->getGradicule())
			{
				window.draw(va);
			}

			window.draw(pproj->getGradiculeLine());
		}
		window.draw(timeText);
		window.display();
	}

	if (ptess != nullptr) delete ptess;
	if (pproj != nullptr) delete pproj;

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
 * Function: parseCmdOption
 *
 * Abstract: This parses a command line option, grabbing the command argument and then parsing out any options passed
 *           along with the argument.  The deliminator is a color (':') and options are separated by comma's.  For 
 *           example using the dymaxion (icosahedral subdivision) tessellation the number of subdivisions need to be 
 *           passed:
 *              -r icosahedral:7 would return the pair ("icosahedral:, 7)
 *
 * Input   : optarg -- [in] The optional argument to parse
 *
 * Returns : a std::pair of the argument value and the parameter.  
 *
 * Written : Nov 2026(gkhuber)
 *********************************************************************************************************************/
std::pair<std::string, std::optional<int32_t>> parseCmdOption(std::string optarg)
{
	size_t nLoc = -1;
	std::pair<std::string, std::optional<int>> ret = { optarg, std::nullopt };


	if (std::string::npos == (nLoc = optarg.find(':')))
	{
		ret.first = optarg;
	}
	else
	{
		std::string opt = optarg.substr(0, nLoc);
		std::string arg = optarg.substr(nLoc + 1);

		ret.first = opt;
		ret.second = std::optional<int>(atoi(arg.c_str()));

	}

	return ret;

}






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
	std::cout << "t <name>      use name as the tessellation method, currently supported methods  " << std::endl;
	std::cout << "                  \"rectangular\" (\"rect\"), icosahederal (\"icos\")           " << std::endl;
	std::cout << "v             displays program version, and then exits                          " << std::endl;
	std::cout << "h             displays a short usage screen (this screen) and then exits        " << std::endl;
}

