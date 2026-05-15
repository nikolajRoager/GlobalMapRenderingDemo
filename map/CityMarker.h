//
// Created by nikolaj on 5/9/26.
//

#ifndef LCCRENDERINGDEMO_CITYMARKER_H
#define LCCRENDERINGDEMO_CITYMARKER_H
#include <string>

#include "../TexWrap.h"


struct CityMarker {
    std::string name_;
    std::string country_;
    std::string region_;
    double longitude_=0;
    double latitude_=0;
    double mapPxX_=0;
    double mapPxY_=0;
    int population_ =0;
    double minScale_ = 0.0;
    bool isCapital_=false;
    TexWrap nameTexture_;

    CityMarker(const std::string& name, const std::string& country, const std::string& region,double longitude, double latitude,double mapPxX, double mapPxY, int population, double minScale, bool isCapital, SDL_Renderer* renderer, TTF_Font* nameFont);
};


#endif //LCCRENDERINGDEMO_CITYMARKER_H