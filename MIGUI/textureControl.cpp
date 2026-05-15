//
// Created by nikolaj on 2/27/26.
//

#include "textureControl.h"

#include <utility>

textureControl::textureControl(std::shared_ptr<const TexWrap> tex, Uint8 R, Uint8 G, Uint8 B) : control(), texture_(std::move(tex)) {
    width_=texture_->getWidth();
    height_=texture_->getHeight();
    R_=R;
    G_=G;
    B_=B;
};

void textureControl::render(SDL_Renderer *renderer, int screenWidth, int screenHeight, int depth, SDL_Rect& clip) {
    if (depth==depth_)
        texture_->render(x0_,y0_,R_,G_,B_,renderer,clip);
}

