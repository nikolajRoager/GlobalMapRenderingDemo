//
// Created by nikolaj on 5/15/26.
//

#ifndef LCCRENDERINGDEMO_EMPTYCONTROL_H
#define LCCRENDERINGDEMO_EMPTYCONTROL_H
#include <SDL2/SDL_rect.h>
#include <SDL2/SDL_render.h>

#include "control.h"

/// An empty control with no content
class emptyControl : public control{
public:
    emptyControl() = default;
    ~emptyControl() override = default;

    void render(SDL_Renderer *renderer, int screenWidth, int screenHeight, int depth, SDL_Rect& clip) override {};
};


#endif //LCCRENDERINGDEMO_EMPTYCONTROL_H