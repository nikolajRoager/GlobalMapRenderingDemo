//
// Created by nikolaj on 2/17/26.
//

#include "Scene.h"

#include <atomic>
#include <chrono>
#include <complex>
#include <fstream>
#include <iostream>
#include "glm/glm.hpp"

#include "getAssets.h"
#include "ThreadPool.h"
#include "MIGUI/emptyControl.h"
#include "MIGUI/mouseOverControl.h"
#include "MIGUI/stackControl.h"
#include "MIGUI/tableControl.h"
#include "MIGUI/tableControl.h"
#include "MIGUI/textureControl.h"
#include "thirdPartyLibraryInclude/json.hpp"

//AI generated code for loading highway segments
std::vector<HighwaySegment> loadSegments(const fs::path& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("Cannot open file for reading: " + path.string());

    uint64_t segCount = 0;
    f.read(reinterpret_cast<char*>(&segCount), sizeof(segCount));

    std::vector<HighwaySegment> segments;
    segments.reserve(segCount);

    std::vector<std::pair<double, double>> pointBuf;

    for (uint64_t i = 0; i < segCount; ++i) {
        uint32_t ptCount = 0;
        f.read(reinterpret_cast<char*>(&ptCount), sizeof(ptCount));

        pointBuf.resize(ptCount);
        if (ptCount > 0)
            f.read(reinterpret_cast<char*>(pointBuf.data()),
                   ptCount * sizeof(std::pair<double, double>));

        segments.emplace_back(pointBuf);
    }

    if (!f && !f.eof())
        throw std::runtime_error("Read error on file: " + path.string());

    return segments;
}


Scene::Scene(SDL_Renderer *renderer,int screenWidth, int screenHeight, TTF_Font *smallFont, TTF_Font *midFont, TTF_Font *largeFont):
nauticalMileTexture_(" nmi",renderer,smallFont),
meterTexture_(" m",renderer,smallFont),
smallNumberRenderer_(0,smallFont,renderer),
st_("st",renderer,smallFont),
nd_("nd",renderer,smallFont),
th_("th",renderer,smallFont),
rd_("rd",renderer,smallFont),
colon_(":",renderer,smallFont),
monthNames_{
    TexWrap(" of January ",renderer,smallFont),
    TexWrap(" of February ",renderer,smallFont),
    TexWrap(" of March ",renderer,smallFont),
    TexWrap(" of April ",renderer,smallFont),
    TexWrap(" of May ",renderer,smallFont),
    TexWrap(" of June ",renderer,smallFont),
    TexWrap(" of July ",renderer,smallFont),
    TexWrap(" of August ",renderer,smallFont),
    TexWrap(" of September ",renderer,smallFont),
    TexWrap(" of October ",renderer,smallFont),
    TexWrap(" of November ",renderer,smallFont),
    TexWrap(" of December ",renderer,smallFont),
        },
mapBounds_()//For some reason the compiler complained that mapBounds was uninitialized, even though I clearly initialize it later
{
    //First launch the threadpool and start loading everything
    //Using a threadpool is CRAZY overkill for this project,
    std::vector<fs::path> textureRequests
    {
        fs::path("textures")/"cityMarker.png",
        fs::path("textures")/"compass.png",
        fs::path("textures")/"ruler.png",
        fs::path("textures")/"toolbar"/"showCities.png",
        fs::path("textures")/"toolbar"/"showDayNight.png"
    };

    ThreadPool loadingPool(std::thread::hardware_concurrency());

    textureManager_.launchTextureLoading(textureRequests, assetsPath(),loadingPool);

    //While the threadpools are loading in the background, load other stuff
    prevScreenWidth_ = screenWidth;
    prevScreenHeight_ = screenHeight;
    //Lambert conical conformal projection class, handles basic map math
    projection_=LCCProjection (
        /*lambda0*/ 0.0,
        /*phi0*/    LCCProjection::deg2rad(45.0),
        /*phi1*/    LCCProjection::deg2rad(20.0),
        /*phi2*/    LCCProjection::deg2rad(60.0),
        /*R*/       6371000.0   // Earth radius in metres
    );

    mapBounds_ = projection_.computeBoundsDeg(-180, 180, -56, 84);

    //=========Load data for chunks===========
    std::ifstream chunkDataFile(assetsPath()/"chunkData.json");
    if (!chunkDataFile.is_open()) {
        throw std::runtime_error("Could not open chunkData.json");
    }
    nlohmann::json chunkDataJson;
    chunkDataFile >> chunkDataJson;

    //Load all chunks saved in the json list
    int chunkResolution = chunkDataJson["chunkSize"].get<int>();

    mapWidthPx_ = chunkDataJson["width"];
    mapHeightPx_ = chunkDataJson["height"];
    for (const auto& chunkJson : chunkDataJson["chunks"]) {
        int x = chunkJson ["x"].get<int>();
        int y = chunkJson ["y"].get<int>();
        int xId = chunkJson ["xId"].get<int>();
        int yId = chunkJson ["yId"].get<int>();
        int n = chunkJson ["zoomLevel"].get<int>();

        double minScale = 1.0 / ((1<<(n+1)));
        double maxScale = 1.0 / (1<<n);
        //The list of chunks is pointers to avoid calling move constructor
        //This DOES NOT load the texture associated with the chunk, that is done in run-time when the chunk is near view
        mapChunks_.push_back(std::make_unique<Chunk>(xId,yId,x,y,n,chunkResolution*(1<<n),chunkResolution*(1<<n),minScale,maxScale,chunkResolution));
    }
    chunkDataFile.close();

    std::cout<< "Loaded "<<mapChunks_.size()<<" chunks"<<std::endl;


    //======Load data for city markers==========
    std::ifstream cityDataFile(assetsPath()/"cities.json");
    if (!cityDataFile.is_open()) {
        throw std::runtime_error("Could not open cities.json");
    }
    nlohmann::json cityDataJson;
    cityDataFile>> cityDataJson;

    for (const auto& cityJson: cityDataJson["cities"]) {
       double longitude =cityJson["long"].get<double>();
       double latitude = cityJson["lat"].get<double>();

        auto lccXY = projection_.toXY(longitude,latitude);

        int population = cityJson["population"].get<int>();
        double maxScale = 1.0;

        bool capital = cityJson["capital"].get<bool>();

        if (population > 5000000 || capital) {
            maxScale = 0;
        }
        else if (population > 2000000) {
            maxScale = 1.0/8.0;
        }
        else if (population > 1000000) {
            maxScale = 1.0/4.0;
        }
        else if (population > 500000) {
            maxScale = 1.0/2.0;
        }
        else if (population > 200000) {
            maxScale = 1.0;
        }
        else if (population > 100000) {
            maxScale = 2.0;
        }
        else if (population > 50000) {
            maxScale = 4.0;
        }
        else {
            maxScale = 8.0;
        }

        //Scale from LCC XY coordinate to x,y coordinate in pixels on the map
        double mapPxX = (lccXY.first-mapBounds_.xMin)*(mapWidthPx_)/(mapBounds_.xMax-mapBounds_.xMin) ;
        double mapPxY = (mapHeightPx_)-(lccXY.second-mapBounds_.yMin)*(mapHeightPx_)/(mapBounds_.yMax-mapBounds_.yMin);


        cityMarkers_.emplace_back(cityJson["name"].get<std::string>(),cityJson["country"].get<std::string>(),cityJson["region"].get<std::string>(),longitude,latitude,mapPxX,mapPxY,population,maxScale,capital,renderer,smallFont);
    }
    std::cout<<"Loading highway segments"<<std::endl;
    //For now, highways have too poor performance and are not included
    //highwaySegments_=loadSegments(assetsPath()/"Highways.bin");
    for (auto& highwaySegment : highwaySegments_) {
        for (auto& point : highwaySegment.points_) {
            auto lccXY = projection_.toXY(point.first*M_PI/180.0,point.second*M_PI/180.0);
            //Scale from LCC XY coordinate to x,y coordinate in pixels on the map
            double mapPxX = (lccXY.first-mapBounds_.xMin)*(mapWidthPx_)/(mapBounds_.xMax-mapBounds_.xMin) ;
            double mapPxY = (mapHeightPx_)-(lccXY.second-mapBounds_.yMin)*(mapHeightPx_)/(mapBounds_.yMax-mapBounds_.yMin);
            point.first = mapPxX;
            point.second = mapPxY;
        }
    }


    //====Set up time====
    currentGameTime_ = std::chrono::sys_days{std::chrono::year{2012} / 1 / 1};
    timewarpFactor_ = 10800; //1 month per 4 minute, roughly 1 day per 8 seconds
    firstUpdate_ = true;
    recalcDayNightCells(screenWidth,screenHeight);

    // Create once:
    nightTex_ = SDL_CreateTexture(renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        dayNightCellWidth_, dayNightCellHeight_);
    SDL_SetTextureBlendMode(nightTex_, SDL_BLENDMODE_BLEND);

    //==Finally let the loading of images finish with a loading bar (might not be needed)==

    //Then display a loading bar
    while (textureManager_.getLoadedAssets()< textureManager_.getAssetsToLoad()&& !textureManager_.isCanceled()) {
        //Respond to window resize events;
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_WINDOWEVENT) {
                switch (event.window.event) {
                    case SDL_WINDOWEVENT_SIZE_CHANGED:
                        screenWidth= event.window.data1;
                        screenHeight= event.window.data2;
                        break;
                    default:
                        break;
                }
            }
        }

        SDL_SetRenderDrawColor(renderer, 0x00, 0x00, 0x00, 0x00);
        SDL_RenderClear(renderer);
        SDL_Rect loadingBarRect = {
            0, screenHeight/ 2, static_cast<int>((screenWidth* textureManager_.getLoadedAssets()) / textureManager_.getAssetsToLoad()), screenHeight/ 4
        };
        SDL_SetRenderDrawColor(renderer, 0x00, 0xFF, 0x00, 0xFF);

        SDL_RenderFillRect(renderer, &loadingBarRect);

        SDL_RenderPresent(renderer);
    }

    if (textureManager_.isCanceled()) {
        throw std::runtime_error("The loading cancelled with the following error: " + textureManager_.getErrorMessage());
    }

    std::cout << "Finalizing" << std::endl;
    textureManager_.uploadTexturesToGPU(renderer);

    cityMarkerTexture_=textureManager_.getTexWrap(fs::path("textures")/"cityMarker.png");
    compassTexture_=textureManager_.getTexWrap(fs::path("textures")/"compass.png");
    rulerTexture_=textureManager_.getTexWrap(fs::path("textures")/"ruler.png");

    //Set up UI, this requires that the textures are loaded
    std::shared_ptr<control> showCitiesButtonMouseoverTextureControl = std::make_shared<textureControl>(std::make_shared<TexWrap>("Toggle city visibility",renderer,smallFont));
    std::shared_ptr<control> showCitiesButtonTextureControl = std::make_shared<textureControl>(textureManager_.getTexWrap(fs::path("textures")/"toolbar"/"showCities.png"));
    std::shared_ptr<control> showCitiesButtonContent = std::make_shared<mouseOverControl>(showCitiesButtonTextureControl ,showCitiesButtonMouseoverTextureControl);
    toggleCityVisibilityButton_= std::make_shared<buttonControl>(showCitiesButtonContent);

    //Set up UI, this requires that the textures are loaded
    std::shared_ptr<control> showDayNightButtonMouseoverTextureControl = std::make_shared<textureControl>(std::make_shared<TexWrap>("Toggle day/night visibility",renderer,smallFont));
    std::shared_ptr<control> showDayNightButtonTextureControl = std::make_shared<textureControl>(textureManager_.getTexWrap(fs::path("textures")/"toolbar"/"showDayNight.png"));
    std::shared_ptr<control> showDayNightButtonContent = std::make_shared<mouseOverControl>(showDayNightButtonTextureControl ,showDayNightButtonMouseoverTextureControl);
    toggleDayNightVisibilityButton_= std::make_shared<buttonControl>(showDayNightButtonContent);

    std::shared_ptr<control> bar = std::make_shared<stackControl>(stackControl::orientation::HORIZONTAL,std::vector<std::shared_ptr<control>>{toggleCityVisibilityButton_,toggleDayNightVisibilityButton_});
    std::shared_ptr<control> empty = std::make_shared<emptyControl>();//An empty control which will take up the rest of the space with nothing (so we can see the program)


    std::shared_ptr<control> mainTable = std::make_shared<tableControl>(screenWidth,screenHeight,std::vector<tableControl::rowOrCol>{tableControl::rowOrCol(tableControl::rowOrCol::EXPAND,screenHeight-64),tableControl::rowOrCol(tableControl::rowOrCol::FIXED,64)},std::vector<tableControl::rowOrCol>{tableControl::rowOrCol(tableControl::rowOrCol::EXPAND,screenWidth)},std::vector<std::shared_ptr<control> >{empty,bar},std::vector<tableControl::background>{tableControl::background(),tableControl::background(128,128,255)});

    gui_=std::make_unique<GUIManager>(mainTable);


    //Prepare the loading pool which takes care of dynamic loading of chunks
    dynamicChunkLoaderPool_ = std::make_unique<ThreadPool>(std::min(static_cast<unsigned int>(4),std::thread::hardware_concurrency()));
}

Scene::~Scene() {
    if (dynamicChunkLoaderPool_!=nullptr) {
        dynamicChunkLoaderPool_->cancel();
        //Triggers destructor, which waits for all threads to finish
        dynamicChunkLoaderPool_=nullptr;
    }
    if (nightTex_!=nullptr) {
        SDL_DestroyTexture(nightTex_);
    }
    //The destructor of unique_ptr calls the destructor of the threadpool and chunks at the end of this destructor
}

void Scene::update(SDL_Renderer *renderer, int screenWidth, int screenHeight, const inputData &userInputs, unsigned int millis, unsigned int dmillis, TTF_Font *smallFont, TTF_Font *midFont, TTF_Font *largeFont) {
    gui_->update(userInputs,screenWidth,screenHeight);
    if (toggleCityVisibilityButton_->isClicked()) {
        citiesVisible_=!citiesVisible_;
    }
    if (toggleDayNightVisibilityButton_->isClicked()) {
        dayNightVisible_=!dayNightVisible_;
    }

    //Update time
    std::chrono::milliseconds programDt{ firstUpdate_ ? 0 : dmillis};
    std::chrono::milliseconds gameDt= std::chrono::duration_cast<std::chrono::milliseconds>(programDt* timewarpFactor_);

    if (firstUpdate_)
        firstUpdate_ = false;

    currentGameTime_ += gameDt;

    bool moved = false;
    //Map controls
    if (userInputs.scroll!=0) {
        zoomLevel_+=userInputs.scroll;
        double newScale =pow(1.1,zoomLevel_);

        //When scaling, the mouse position on the map, mx and my, should remain unchanged, the map top left x/y should be shifted accordingly
        //This should remain unchanged when we move the mouse or scale
        oldMouseMapX_ = (userInputs.mouseXPx-mapTopLeftX_)/scale_;
        oldMouseMapY_ = (userInputs.mouseYPx-mapTopLeftY_)/scale_;

        scale_=newScale;

        //That way oldMouseMapX_ , oldMouseMapY_ is held constant
        mapTopLeftX_=userInputs.mouseXPx- oldMouseMapX_*scale_;
        mapTopLeftY_=userInputs.mouseYPx- oldMouseMapY_*scale_;
        moved = true;
    }
    if (userInputs.leftMouseDown && !userInputs.prevLeftMouseDown) {
        //This should remain unchanged when we move the mouse or scale
        oldMouseMapX_ = (userInputs.mouseXPx-mapTopLeftX_)/scale_;
        oldMouseMapY_ = (userInputs.mouseYPx-mapTopLeftY_)/scale_;
    }
    else if (userInputs.leftMouseDown) {
        //That way oldMouseMapX_ , oldMouseMapY_ is held constant
        mapTopLeftX_=userInputs.mouseXPx- oldMouseMapX_*scale_;
        mapTopLeftY_=userInputs.mouseYPx- oldMouseMapY_*scale_;
        moved = true;
    }

    if (prevScreenWidth_!=screenWidth || prevScreenHeight_!=screenHeight) {
        //Redo night texture
        if (nightTex_!=nullptr) {
            SDL_DestroyTexture(nightTex_);
        }

        //Recalculate sunlight
        recalcDayNightCells(screenWidth,screenHeight);
        nightTex_ = SDL_CreateTexture(renderer,
            SDL_PIXELFORMAT_RGBA8888,
            SDL_TEXTUREACCESS_STREAMING,
            dayNightCellWidth_, dayNightCellHeight_);
        SDL_SetTextureBlendMode(nightTex_, SDL_BLENDMODE_BLEND);
        prevScreenWidth_=screenWidth;
        prevScreenHeight_=screenHeight;
    }
    else if (moved) {
        recalcDayNightCells(screenWidth,screenHeight);
    }

    //Either way, update night texture
    if (dayNightVisible_)
        updateNightTexture();


    //Update which tiles are in view
    for (auto &chunk: mapChunks_) {
        chunk->update(static_cast<int>(mapTopLeftX_), screenWidth, static_cast<int>(mapTopLeftY_) , screenHeight, scale_, renderer);
        if (!chunk->isLoadedOnCPU() && !chunk->isQueuedToLoad() && chunk->shouldBeLoaded()) {
            //Tell this chunk that we are taking care of it
            chunk->queueToLoad();
            dynamicChunkLoaderPool_->enqueue([&chunk,this]() {
                try {
                    chunk->loadOnCPU();
                }
                //If something went wrong, quit the chunk loading and set a flag to quit the program
                catch (std::exception &e) {
                    bool expected = false;
                    if (cancelChunkLoader_.compare_exchange_strong(expected, true)) {
                        chunkLoaderError_= e.what();
                    }
                    dynamicChunkLoaderPool_->cancel();
                }
            });
        }
    }

    //This is true if something went wrong in the chunk loader. For now throw an exception, it will be caught in the main loop, the program will quit, and the destructor of the scene will be called
    //This will be triggered if someone deleted or changed part of the map while the program is running
    if (cancelChunkLoader_.load()) {
        throw std::runtime_error("There was an error loading a chunk, error: "+chunkLoaderError_);
    }
}

bool Scene::screenPixelToLonLat(int screenPxX, int screenPxY, std::pair<double, double> &longLat) const {
    double mapPxX= (screenPxX-mapTopLeftX_)/scale_;
    double mapPxY= (screenPxY-mapTopLeftY_)/scale_;
    bool outOfBounds = (mapPxX<0 || mapPxY<0 || mapPxX>static_cast<double>(mapWidthPx_) || mapPxY>static_cast<double>(mapHeightPx_));

    if (!outOfBounds) {
        //Scale pixel x/y to the bounding box, this becomes the x and y coordinate in the LCC projection
        double lccX = static_cast<double>(mapPxX)*(mapBounds_.xMax-mapBounds_.xMin)/static_cast<double>(mapWidthPx_)+mapBounds_.xMin;
        double lccY = static_cast<double>(static_cast<double>(mapHeightPx_)-mapPxY)*(mapBounds_.yMax-mapBounds_.yMin)/static_cast<double>(mapHeightPx_)+mapBounds_.yMin;

        //Use an (AI generated) projection class to get the longitude/latitude on the map
        longLat = projection_.toLonLat(lccX,lccY);
        double lambda = longLat.first;

        //This is a signal that we are outside the bounds of the conical map, just leave the pixel the default black
        if (lambda>M_PI || lambda< -M_PI)
            outOfBounds = true;
    }
    return !outOfBounds;
}


void Scene::render(SDL_Renderer *renderer, int screenWidth, int screenHeight, const inputData &userInputs, unsigned int millis, unsigned int pmillis) const {
    SDL_Rect textClip{0,0,screenWidth,screenHeight};

    for (const auto &chunk: mapChunks_) {
        chunk->draw(static_cast<int>(mapTopLeftX_), static_cast<int>(mapTopLeftY_), scale_, renderer);
    }

    if (scale_>=0.25)
        for (const auto &highwaySegment: highwaySegments_) {
            SDL_SetRenderDrawColor(renderer,255,0,0,255);
            for (int i = 0; i+1 < highwaySegment.points_.size(); i++) {
                double x1 =mapTopLeftX_+scale_*highwaySegment.points_[i].first;
                double y1 =mapTopLeftY_+scale_*highwaySegment.points_[i].second;
                double x2 =mapTopLeftX_+scale_*highwaySegment.points_[i+1].first;
                double y2 =mapTopLeftY_+scale_*highwaySegment.points_[i+1].second;
                if (x1>0 && x1<screenWidth && y1>0 && y1<screenHeight && x2>0 && x2<screenWidth && y2>0 && y2<screenHeight)
                    SDL_RenderDrawLine(renderer,x1,y1,x2,y2);
            }
        }
    if (citiesVisible_)
        for (const auto &city : cityMarkers_) {
            if (scale_>city.minScale_) {
                cityMarkerTexture_->render(mapTopLeftX_+city.mapPxX_*scale_,mapTopLeftY_+city.mapPxY_*scale_,renderer,1.0,true,true);
                city.nameTexture_.render(mapTopLeftX_+city.mapPxX_*scale_,mapTopLeftY_+city.mapPxY_*scale_,0,0,0,renderer);
            }
        }

    //If the flag to render day night is set to true
    if (dayNightVisible_) {
        SDL_Rect dst = {0, 0, screenWidth, screenHeight};
        SDL_RenderCopy(renderer, nightTex_, nullptr, &dst);
    }

    //The compass will be rendered here
    int compassX = compassTexture_->getWidth()/2;
    int compassY = compassTexture_->getHeight()/2;

    //Calculate compass bearing
    std::pair<double, double> longLatCompass;
    bool compassOutOfBounds = !screenPixelToLonLat(compassX, compassY, longLatCompass);
    double convergence = 0.0;

    if (!compassOutOfBounds) {
        convergence =  projection_.convergence(longLatCompass.first);
    }

    if (!compassOutOfBounds)
        compassTexture_->render(compassX,compassY,renderer,1,true,true,false,1,0,-convergence);

    //Put the ruler next to the compass
    int rulerX = compassTexture_->getWidth();
    //The pixel position of the thing part where we measure the length
    int rulerY = rulerTexture_->getHeight();

    rulerTexture_->render(rulerX,0,renderer);


    //Calculate yardstick length

    //First get the endpoints
    std::pair<double, double> longLat0Ruler;
    bool rulerOutOfBounds = !screenPixelToLonLat(rulerX, rulerY, longLat0Ruler);
    auto LccXY0ruler= projection_.toXY(longLat0Ruler.first,longLat0Ruler.second);

    std::pair<double, double> longLat1Ruler;
    rulerOutOfBounds = !screenPixelToLonLat(rulerX+rulerTexture_->getWidth(), rulerY, longLat1Ruler) || rulerOutOfBounds ;
    auto LccXY1ruler= projection_.toXY(longLat1Ruler.first,longLat1Ruler.second);

    if (!rulerOutOfBounds) {
        double rulerDistance = projection_.yardstickLength(LccXY0ruler.first,LccXY0ruler.second,LccXY1ruler.first,LccXY1ruler.second);

        if (rulerDistance<1852) {
            int w = smallNumberRenderer_.render(static_cast<int>(rulerDistance),static_cast<double>(rulerX),static_cast<double>(rulerY),255,0,0,renderer,textClip);
            meterTexture_.render(rulerX+w,rulerY,255,0,0,renderer);
        }
        else {
            int w = smallNumberRenderer_.render(static_cast<int>(rulerDistance/1852),static_cast<double>(rulerX),static_cast<double>(rulerY),255,0,0,renderer,textClip);
            nauticalMileTexture_.render(rulerX+w,rulerY,255,0,0,renderer);
        }
    }


    //Print date and time UTC
    {
        auto days = floor<std::chrono::days>(currentGameTime_);
        std::chrono::year_month_day ymd{days};

        auto timeOfDay = currentGameTime_ - days;
        std::chrono::hh_mm_ss hms{timeOfDay};

        int year =static_cast<int>(ymd.year());
        unsigned month =static_cast<unsigned>(ymd.month());
        unsigned day = static_cast<unsigned>(ymd.day());
        int hour=static_cast<int>(hms.hours().count());
        int minute=static_cast<int>(hms.minutes().count());

        int X =rulerX+rulerTexture_->getWidth();
        int dayNumber = static_cast<int>((day));
        X+=smallNumberRenderer_.render(dayNumber ,X,0,255,0,0,renderer,textClip);
        if (dayNumber==1 || dayNumber == 21 || dayNumber==31) {
            st_.render(X,0,255,0,0,renderer);
            X+=st_.getWidth();
        }
        else if (dayNumber==2 || dayNumber == 22) {
            nd_.render(X,0,255,0,0,renderer);
            X+=nd_.getWidth();
        }
        else if (dayNumber==3 || dayNumber == 23) {
            rd_.render(X,0,255,0,0,renderer);
            X+=rd_.getWidth();
        }
        else {
            th_.render(X,0,255,0,0,renderer);
            X+=th_.getWidth();
        }
        monthNames_[month-1].render(X,0,255,0,0,renderer);
        X+=monthNames_[month-1].getWidth();
        X+=smallNumberRenderer_.render(year,X,0,255,0,0,renderer,textClip);
        X+=16;
        X+=smallNumberRenderer_.render(hour,X,0,255,0,0,renderer,textClip);
        colon_.render(X,0,255,0,0,renderer);
        X+=colon_.getWidth();
        smallNumberRenderer_.render(minute,X,0,255,0,0,renderer,textClip);

    }

    gui_->render(renderer,screenWidth,screenHeight);

#ifdef DEBUG_PRINT_OVERVIEW
    //DEBUG, print an overview of the status of chunks
    for (const auto &chunk: mapChunks_) {
        int chunkLoadedDisplayGap=2;
        int chunkLoadedDisplayWidth=8;
        int xLoadedDisplay = chunk->getXId()*(chunkLoadedDisplayWidth+chunkLoadedDisplayGap);
        int yLoadedDisplay = chunk->getYId()*(chunkLoadedDisplayWidth+chunkLoadedDisplayGap);

        if (chunk->getLevel()==1)
            xLoadedDisplay +=(chunkLoadedDisplayWidth+chunkLoadedDisplayGap)*(87+1);
        else if (chunk->getLevel()==2)
            xLoadedDisplay +=(chunkLoadedDisplayWidth+chunkLoadedDisplayGap)*(87+87/2+2);
        else if (chunk->getLevel()==3)
            xLoadedDisplay +=(chunkLoadedDisplayWidth+chunkLoadedDisplayGap)*(87+87/2+87/4+4);
        else if (chunk->getLevel()==4)
            xLoadedDisplay +=(chunkLoadedDisplayWidth+chunkLoadedDisplayGap)*(87+87/2+87/4+87/8+6);
        else if (chunk->getLevel()==5)
            xLoadedDisplay +=(chunkLoadedDisplayWidth+chunkLoadedDisplayGap)*(87+87/2+87/4+87/8+87/16+8);
        else if (chunk->getLevel()==6)
            xLoadedDisplay +=(chunkLoadedDisplayWidth+chunkLoadedDisplayGap)*(87+87/2+87/4+87/8+87/16+87/32+10);

        if (chunk->isLoadedOnGPU())
            SDL_SetRenderDrawColor(renderer, 0, 255, 0, 255);
        else if (chunk->shouldBeLoaded() )
            SDL_SetRenderDrawColor(renderer, 255, 255, 0, 255);
        else if (chunk->isLoadedOnCPU())
            SDL_SetRenderDrawColor(renderer, 255, 0, 0, 255);
        else
            SDL_SetRenderDrawColor(renderer, 125, 125, 125, 255);
        SDL_Rect LoadedDisplay {xLoadedDisplay,yLoadedDisplay,chunkLoadedDisplayWidth, chunkLoadedDisplayWidth};
        SDL_RenderFillRect(renderer,&LoadedDisplay);
    }
#endif
}

//AI generated ... but I manually corrected the constants to make it fit observed data
//This is only an approximation, good enough for games and demos
glm::dvec3 Scene::getSunDirection(std::chrono::sys_time<std::chrono::milliseconds> time) {
    using namespace std::chrono;

    // 1. Days since J2000.0 (January 1, 2000, 12:00:00 UTC)
    // J2000 is 946728000 seconds after the Unix Epoch
    auto j2000 = sys_days{2000y/January/1} + 12h;
    double days_since_j2000 = duration_cast<duration<double, std::ratio<86400>>>(time - j2000).count();

    // 2. Calculate Mean Longitude of the Sun (Simplified)
    // The Sun moves ~0.9856 degrees per day.
    // At J2000, the Mean Longitude was ~280.46 degrees.
    double L = 280.46 + 0.9856474 * days_since_j2000;

    // 3. Convert to Radians and normalize
    double lambda = L * (std::numbers::pi / 180.0);

    // 4. Axial Tilt (Obliquity)
    double epsilon = 23.439 * (std::numbers::pi / 180.0);

    // 5. Sun position in Ecliptic coordinates (assuming circular orbit)
    // On the Equinox (lambda = 0), this yields {1, 0, 0}
    glm::dvec3 sun_ecliptic = {
        std::cos(lambda),
        std::sin(lambda) * std::cos(epsilon),
        std::sin(lambda) * std::sin(epsilon)
    };

    // 6. Earth's Rotation (Greenwich Sidereal Time)
    // We need to know which way the Prime Meridian is facing.
    // At 12:00 UTC, the Sun is roughly at Longitude 0.
    // A simple approximation:
    auto day_fraction = (time.time_since_epoch() % 24h).count() / (double)duration_cast<milliseconds>(24h).count();

    // This angle aligns the Earth's rotation so that at noon UTC,
    // the +X axis (Long 0) faces the general direction of the sun.
    double rotation_angle = 2.0 * std::numbers::pi * (day_fraction - 0.72);

    // Rotate Sun vector around Z-axis (Earth's rotation)
    double cosR = std::cos(-rotation_angle);
    double sinR = std::sin(-rotation_angle);

    return {
        sun_ecliptic.x * cosR - sun_ecliptic.y * sinR,
        sun_ecliptic.x * sinR + sun_ecliptic.y * cosR,
        sun_ecliptic.z
    };
}
glm::dvec3 Scene::geoCoordinateToCartCoordinate(double longitude, double latitude) {
    double cosLat = cos(latitude);
    double sinLat = sin(latitude);
    double cosLong = cos(longitude);
    double sinLong = sin(longitude);
    return {
        cosLat*cosLong,
        cosLat*sinLong,
        sinLat};
}

//Heavy trigonometry operations, should only be called when needed
void Scene::recalcDayNightCells(int screenWidth, int screenHeight) {
    dayNightCellWidth_=screenWidth/8;
    dayNightCellHeight_=screenHeight/8;
    dayNightCells_.resize(dayNightCellWidth_*dayNightCellHeight_);

    for (int gy = 0; gy < dayNightCellHeight_; gy++) {
        for (int gx = 0; gx < dayNightCellWidth_; gx++) {
            std::pair<double,double> ll;
            bool valid = screenPixelToLonLat(gx*8, gy*8, ll);
            dayNightCells_[gy * dayNightCellWidth_+ gx].valid_=valid;
            if (valid) {
                dayNightCells_[gy * dayNightCellWidth_+ gx].location_=geoCoordinateToCartCoordinate(ll.first,ll.second);
            }
        }
    }
}

void Scene::updateNightTexture() {
    std::vector<uint32_t> pixels(dayNightCellWidth_*dayNightCellHeight_);
    //Get the sun vector from the current date and time
    glm::dvec3 sunVector = getSunDirection(currentGameTime_);
    for (int i = 0; i < dayNightCells_.size(); i++)
    {
        auto& cell = dayNightCells_[i];
        if (cell.valid_) {
            double d = glm::dot(dayNightCells_[i].location_, sunVector);
            double alpha = std::clamp(-d * 4.0, 0.0, 1.0); // twilight band
            pixels[i] = (uint32_t)(alpha * 180) << 0 | 0x000000'00;
        }
        else
            pixels[i] = 0x00000000; // fully transparent
    }

    void* texPixels; int pitch;
    SDL_LockTexture(nightTex_, nullptr, &texPixels, &pitch);
    memcpy(texPixels, pixels.data(), pixels.size() * sizeof(uint32_t));
    SDL_UnlockTexture(nightTex_);
}
