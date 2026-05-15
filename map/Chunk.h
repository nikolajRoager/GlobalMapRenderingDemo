//
// Created by nikolaj on 4/26/26.
//

#ifndef LCCRENDERINGDEMO_CHUNK_H
#define LCCRENDERINGDEMO_CHUNK_H
#include <atomic>
#include <filesystem>
#include <mutex>
#include <SDL2/SDL_render.h>

namespace fs = std::filesystem;

class Chunk {
public:
    ///Constructor, this does not load the image from a file
    Chunk(int xId, int yId, int x, int y, int level, int width, int height, double minScale, double maxScale, int chunkResolution);
    ///Destructor
    ~Chunk();
    ///Move constructor not available, use pointers
    Chunk(Chunk&& other) noexcept = delete;
    ///Move assignment not available, use pointers
    Chunk& operator=(Chunk&& other) noexcept =delete;

    ///Loads the image from jpeg to CPU
    void loadOnCPU();
    ///Update whether this is uploaded to the GPU, and whether it should be loaded on the CPU. MUST BE RUN ON MAIN THREAD!!!
    void update(int mapTopLeftX, int screenWidth, int mapTopLeftY, int screenHeight,double scale,SDL_Renderer* renderer);
    ///Display this tile if it is uploaded to the GPU,  MUST BE RUN ON MAIN THREAD!!!
    void draw(int mapTopLeftX, int mapTopLeftY, double scale, SDL_Renderer *renderer) const;

    ///Is this chunk ready for display (on the GPU)
    [[nodiscard]] bool isLoadedOnGPU() const {return chunkTexture_!=nullptr;}
    ///Is this chunk loaded (on the CPU)
    [[nodiscard]] bool isLoadedOnCPU() const {return chunkSurface_ != nullptr;}
    ///Should this chunk be loaded from file? doesn't tell us if it already is loaded
    [[nodiscard]] bool shouldBeLoaded() const {return shouldBeLoaded_;}
    ///Is this thing already queue to load? (so we don't add the task to load it to the threadpool twice)
    [[nodiscard]] bool isQueuedToLoad() const {return isQueuedToLoad_;}
    void queueToLoad() {isQueuedToLoad_=true;}


    ///x ID of the chunk, i.e. what number chunk is this from the left corner
    [[nodiscard]] int getXId() const {return xId_;}
    ///y ID of the chunk, i.e. what number chunk is this from the top
    [[nodiscard]] int getYId() const {return yId_;}
    ///zoom level of this chunk is visible at
    [[nodiscard]] int getLevel() const {return level_;}
private:
    ///Is this thing already queue to load?
    std::atomic<bool> isQueuedToLoad_=false;
    ///Where we will load the texture from
    fs::path chunkTexturePath_;
    ///Should this chunk be loaded from disk?
    std::atomic<bool> shouldBeLoaded_;
    ///x, y, and zoom level ID of the chunk
    int xId_, yId_, level_;
    ///Location on the tile in pixels on the total map
    int x_, y_;
    ///Width/height of the texture as displayed, in pixels on the total map, may be much larger than the resolution of the texture
    int widthDisplayed_, heightDisplayed_;
    ///The tile is only rendered when scale is between these two levels
    double maxScale_, minScale_;
    ///Width/height of the loaded texture
    int textureWidth_, textureHeight_;
    ///Pointer to the actual texture, nullptr if this is not loaded on the CPU
    SDL_Texture* chunkTexture_;
    ///Pointer to the surface (CPU texture), nullptr if this is not loaded on the CPU
    SDL_Surface* chunkSurface_;
    ///Mutex to ensure we don't try to access the chunkSurface in different threads.
    std::mutex chunkSurfaceMutex_;
};


#endif //LCCRENDERINGDEMO_CHUNK_H