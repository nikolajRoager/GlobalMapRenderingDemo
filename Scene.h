//
// Created by nikolaj on 2/17/26.
//

#ifndef GLOBEMOVEMENTDEMO_SCENE_H
#define GLOBEMOVEMENTDEMO_SCENE_H
#include <SDL2/SDL_render.h>

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#define GLM_ENABLE_EXPERIMENTAL
#include "glm/glm.hpp"

#include "map/Chunk.h"
#include "map/CityMarker.h"
#include "map/HighwaySegment.h"
#include "inputData.h"
#include "NumberRenderer.h"
#include "textureManager.h"
#include "map/LCCProjection.h"
#include "TexWrap.h"
#include "ThreadPool.h"
#include "MIGUI/guiManager.h"


class Scene {
public:
    Scene(SDL_Renderer* renderer, int screenWidth, int screenHeight, TTF_Font* smallFont, TTF_Font* midFont, TTF_Font* largeFont);
    ~Scene();

    void render(SDL_Renderer* renderer, int screenWidth, int screenHeight,const inputData& userInputs, unsigned int millis, unsigned int pmillis) const;
    void update(SDL_Renderer* renderer, int screenWidth, int screenHeight,const inputData& userInputs,  unsigned int millis, unsigned int dmillis,TTF_Font* smallFont, TTF_Font* midFont, TTF_Font* largeFont);

private:

    // === Some helper functions for round-earth mathematics ===
    bool screenPixelToLonLat(int x, int y, std::pair<double,double>& longLat) const;

    /// Returns a unit vector pointing FROM Earth's centre TOWARD the Sun,
    /// (x = vernal equinox, z = north-pole).
    /// Should ideally be calculated once per frame and reused for all points
    ///@param utc UTC time as sys_time<milliseconds>.
    static glm::dvec3 getSunDirection(std::chrono::sys_time<std::chrono::milliseconds> utc);

    ///Get normalized 3D direction vector from geo coordinates
    ///@param longitude Longitude in radians
    ///@param latitude Latitude in radians
    ///@return Normalized position from center of sphere to location
    static glm::dvec3 geoCoordinateToCartCoordinate(double longitude, double latitude);


    std::vector<std::unique_ptr<Chunk>> mapChunks_;
    std::vector<CityMarker> cityMarkers_;
    std::vector<HighwaySegment> highwaySegments_;

    ///Position of the top-left corner of the map on screen
    double mapTopLeftX_=0.0;
    ///Position of the top-left corner of the map on screen
    double mapTopLeftY_=0.0;
    LCCProjection projection_;
    LCCProjection::Bounds mapBounds_;
    size_t mapWidthPx_;
    size_t mapHeightPx_;

    TextureManager textureManager_;

    std::shared_ptr<const TexWrap> compassTexture_=nullptr;
    std::shared_ptr<const TexWrap> rulerTexture_=nullptr;
    std::shared_ptr<const TexWrap> cityMarkerTexture_=nullptr;
    TexWrap nauticalMileTexture_;
    TexWrap meterTexture_;
    NumberRenderer smallNumberRenderer_;


    ///This threadpool is used for loading jpeg images of the chunks dynamically
    std::unique_ptr<ThreadPool> dynamicChunkLoaderPool_;
    std::atomic<bool> cancelChunkLoader_{false};
    std::string chunkLoaderError_;

    ///Zoom level, scale is exp(zoomLevel);
    int zoomLevel_=0;
    ///scale is exp(zoomLevel);
    double scale_=1.0;

    ///The location of the mouse on the map in map pixels when we started holding down the left mouse button
    double oldMouseMapX_=0.0;
    ///The location of the mouse on the map in map pixels when we started holding down the left mouse button
    double oldMouseMapY_=0.0;

    ///In-game time
    std::chrono::sys_time<std::chrono::milliseconds> currentGameTime_;
    double timewarpFactor_;
    ///True only on the first update, this flag tells us to pretend the game was paused while we loaded
    bool firstUpdate_;

    std::unique_ptr<GUIManager> gui_;

    std::shared_ptr<buttonControl> toggleCityVisibilityButton_;
    std::shared_ptr<buttonControl> toggleDayNightVisibilityButton_;
    bool dayNightVisible_=true;
    bool citiesVisible_=false;
    int prevScreenWidth_;
    int prevScreenHeight_;
    struct DayNightCell {
        glm::dvec3 location_;
        bool valid_;
        DayNightCell(glm::dvec3 loc, bool valid): location_(loc), valid_(valid) {}
        DayNightCell(): location_(0), valid_(false) {}
    };
    std::vector<DayNightCell> dayNightCells_;
    int dayNightCellWidth_=0;
    int dayNightCellHeight_=0;
    SDL_Texture* nightTex_=nullptr;

    ///Heavy trigonometry operations, should only be called when needed
    void recalcDayNightCells(int screenWidth, int screenHeight);
    void updateNightTexture();


    //For calender rendering
    TexWrap st_;
    TexWrap nd_;
    TexWrap rd_;
    TexWrap th_;
    TexWrap colon_;
    std::array<TexWrap, 12> monthNames_;
};


#endif //GLOBEMOVEMENTDEMO_SCENE_H