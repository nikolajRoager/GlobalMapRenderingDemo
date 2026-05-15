//
// Created by nikolaj on 5/10/26.
//

#ifndef LCCRENDERINGDEMO_HIGHWAYSEGMENT_H
#define LCCRENDERINGDEMO_HIGHWAYSEGMENT_H
#include <vector>


struct HighwaySegment {
    ///points of this highway segment in pixels on the map
    std::vector<std::pair<double,double>> points_;

    explicit HighwaySegment(const std::vector<std::pair<double,double>>& points) {
        points_ = points;
    }
};

#endif //LCCRENDERINGDEMO_HIGHWAYSEGMENT_H