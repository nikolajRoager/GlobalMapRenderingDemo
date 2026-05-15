//
// Created by nikolaj on 2/27/26.
//

#ifndef MIGUIDEMO_TEXTURECONTROL_H
#define MIGUIDEMO_TEXTURECONTROL_H
#include "control.h"


class textureControl : public control {
public:
    explicit textureControl(std::shared_ptr<const TexWrap> tex, Uint8 R=255, Uint8 G=255, Uint8 B=255);
    ~textureControl() override = default;

    void render(SDL_Renderer *renderer, int screenWidth, int screenHeight, int depth, SDL_Rect& clip) override;

private:
    std::shared_ptr<const TexWrap> texture_;
    Uint8 R_, G_, B_;
};


#endif //MIGUIDEMO_TEXTURECONTROL_H