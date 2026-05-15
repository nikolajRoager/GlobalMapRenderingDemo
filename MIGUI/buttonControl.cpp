//
// Created by nikolaj on 2/28/26.
//

#include "buttonControl.h"

#include <memory>

buttonControl::buttonControl(const std::shared_ptr<control> &content, Uint8 R, Uint8 G, Uint8 B, bool expandWidth): control() {
    content_=content;
    R_ = R;
    G_ = G;
    B_ = B;
    width_=content_->getWidth();
    height_=content_->getHeight();
    expandWidth_=expandWidth;
}


void buttonControl::update(const inputData& userInputs, int screenWidth, int screenHeight, bool covered, SDL_Rect& clip) {
    int w = content_->getWidth();
    int h = content_->getHeight();
    if (!expandWidth_)
    {
        if (w!=width_) {
            width_=w;
            widthChanged_ = true;
        }
    }
    if (h!=height_) {
        height_=h;
        heightChanged_ = true;
    }

    hover_ =(userInputs.mouseXPx>x0_ && userInputs.mouseYPx>y0_ && userInputs.mouseXPx<width_+x0_ && userInputs.mouseYPx<height_+y0_);
    hoverInherited_ = hover_ || content_->getHoverInherited();
    clicked_ = !covered && hover_ && ((userInputs.leftMouseDown && !userInputs.prevLeftMouseDown) || (userInputs.rightPressed && !userInputs.prevRightMouseDown));

    content_->update(userInputs,screenWidth,screenHeight, covered, clip);
}

void buttonControl::render(SDL_Renderer *renderer, int screenWidth, int screenHeight, int depth, SDL_Rect& clip) {
    if (depth_==depth) {
        if (hover_) {
            SDL_SetRenderDrawColor(renderer,R_>50 ? R_-50 : 0, G_>50 ? G_-50 : 0, B_>50 ? B_-50 : 0, 255);
        }
        else
            SDL_SetRenderDrawColor(renderer, R_, G_, B_, 255);
        SDL_Rect bgr {x0_, y0_, width_,height_};
        SDL_RenderFillRect(renderer, &bgr);
    }
    content_->render(renderer, screenWidth, screenHeight, depth,clip);
}

