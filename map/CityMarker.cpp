//
// Created by nikolaj on 5/9/26.
//

#include "CityMarker.h"

CityMarker::CityMarker(const std::string& name, const std::string& country, const std::string& region,double longitude, double latitude,double mapPxX, double mapPxY, int population, double minScale, bool isCapital, SDL_Renderer* renderer, TTF_Font* nameFont):
nameTexture_(name, renderer, nameFont){
    name_ = name;
    country_ = country;
    region_ = region;
    longitude_ = longitude;
    latitude_ = latitude;
    mapPxX_ = mapPxX;
    mapPxY_ = mapPxY;
    population_ = population;
    minScale_ = minScale;
    isCapital_ = isCapital;
}
