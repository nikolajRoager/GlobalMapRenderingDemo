//
// Created by nikolaj on 4/26/26.
//

#include "Chunk.h"
#include <SDL2/SDL_image.h>
#include <filesystem>
#include <stdexcept>

#include "../getAssets.h"

namespace fs = std::filesystem;

Chunk::Chunk(int xId, int yId, int x, int y, int level, int width, int height, double minScale, double maxScale, int chunkResolution) {
    xId_=xId;
    yId_=yId;
    x_=x;
    y_=y;
    level_=level;
    maxScale_ = maxScale;
    minScale_ = minScale;
    widthDisplayed_ = width;
    heightDisplayed_ = height;
    shouldBeLoaded_ = false;

    //the assetsPath() function returns the currently used assetsPath, for easy maintainability
    chunkTexturePath_  = assetsPath()/"chunks"/("chunk_"+std::to_string(level_)+"_"+std::to_string(xId_)+"_"+std::to_string(yId_)+".jpeg");

    //Not loaded on CPU
    chunkSurface_=nullptr;
    //Since we haven't loaded we can't read the width of the image, so just assume it is what we read from the configuration json
    textureWidth_=chunkResolution;
    textureHeight_=chunkResolution;
    //Not loaded on GPU
    chunkTexture_=nullptr;
}

void Chunk::loadOnCPU() {
    //If the order to load was reversed after we queued, just drop the loading
    if (!shouldBeLoaded_) {
        isQueuedToLoad_ = false;
        return;
    }
    //If double loading happens, just ignore this order to load (should be impossible)
    {
        std::lock_guard<std::mutex> lock(chunkSurfaceMutex_);
        if (chunkSurface_!=nullptr) {
            isQueuedToLoad_ = false;
            return;
        }
    }
    //This is the thing which takes a while
    //Load to a temporary pointer so we don't need to apply our mutex to the chunkSurface
    auto tempSurface = IMG_Load(chunkTexturePath_.string().c_str());
    if (tempSurface == nullptr) {
        throw std::runtime_error("SDL IMG_Load error: " + std::string(SDL_GetError()));
    }
    std::lock_guard<std::mutex> lock(chunkSurfaceMutex_);
    chunkSurface_=tempSurface;
    //It is no longer in queue to be loaded (since it is loaded)
    isQueuedToLoad_ = false;
}

Chunk::~Chunk() {
    if (chunkTexture_!=nullptr)
        SDL_DestroyTexture(chunkTexture_);
    if (chunkSurface_ != nullptr)
        SDL_FreeSurface(chunkSurface_);
}

void Chunk::update(int mapTopLeftX, int screenWidth, int mapTopLeftY, int screenHeight,double scale,SDL_Renderer* renderer) {
    //todo For now, we just set a boolean flag to load, we should replace this with prioritized loading
    //We need to load if it is within a buffer around the screen, and on this level or the two nearby levels
    //todo, think of a better way than double the screen, this loads way to many chunks
    if ((x_+widthDisplayed_)*scale+mapTopLeftX >=-screenWidth && x_*scale+mapTopLeftX<=2*screenWidth &&
        (y_+heightDisplayed_)*scale+mapTopLeftY >=-screenHeight && y_*scale+mapTopLeftY<=2*screenHeight &&
        scale>=minScale_*0.5 && (scale<=maxScale_*2 || level_==0) ) {
        shouldBeLoaded_ = true;
    }
    else
        shouldBeLoaded_ = false;


    //If the image is within the screen, and within the right zoom level
    if (shouldBeLoaded_ && (x_+widthDisplayed_)*scale+mapTopLeftX >=0&& x_*scale+mapTopLeftX<=screenWidth &&
        (y_+heightDisplayed_)*scale+mapTopLeftY >=0&& y_*scale+mapTopLeftY<=screenHeight &&
        scale>=minScale_ && (scale<=maxScale_|| level_==0)) {
        //chunkTexture==nullptr indicates that the texture doesn't exist on the GPU, fix that
        std::lock_guard<std::mutex> lock(chunkSurfaceMutex_);
        if (chunkTexture_==nullptr && chunkSurface_ != nullptr) {
            chunkTexture_= SDL_CreateTextureFromSurface(renderer, chunkSurface_);
            if (chunkTexture_ == nullptr) {
                throw std::runtime_error("Unable to create texture: " + std::string(SDL_GetError()));
            }
        }
        }
    //If we reach this case, then the texture is not visible and doesn't need to take up space on the GPU
    else if (chunkTexture_!= nullptr)
    {
        std::lock_guard<std::mutex> lock(chunkSurfaceMutex_);
        SDL_DestroyTexture(chunkTexture_);
        chunkTexture_ = nullptr;
    }

    //If this thing shouldn't be loaded, free it
    if (!shouldBeLoaded_ && chunkSurface_ != nullptr) {
        std::lock_guard<std::mutex> lock(chunkSurfaceMutex_);
        SDL_FreeSurface(chunkSurface_);
        chunkSurface_ = nullptr;
    }
}


void Chunk::draw(int mapTopLeftX, int mapTopLeftY, double scale, SDL_Renderer *renderer) const {
    //The update function should take care that this is only null when it is outside the image
    if (chunkTexture_!=nullptr) {
        //We add a 1 px overlap, otherwise a visible gap might occassionally open up
        SDL_Rect renderQuad = { static_cast<int>(x_*scale+mapTopLeftX)-1, static_cast<int>(y_*scale+mapTopLeftY)-1, static_cast<int>(widthDisplayed_*scale)+2, static_cast<int>(heightDisplayed_*scale)+2};
        SDL_Rect sourceRect = {0, 0, textureWidth_, textureHeight_};

        SDL_Point centerPoint = {0, 0};
        SDL_RenderCopyEx( renderer, chunkTexture_, &sourceRect, &renderQuad ,0,&centerPoint ,SDL_FLIP_NONE);
    }
}
