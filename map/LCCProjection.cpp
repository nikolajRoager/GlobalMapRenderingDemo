//
// AI generated on 4/19/26.
//

#include "LCCProjection.h"

LCCProjection::LCCProjection(double lambda0, double phi0, double phi1, double phi2, double R)
: lambda0_(lambda0), phi0_(phi0), R_(R)
{
    // Cone constant n
    if (std::abs(phi1 - phi2) < 1e-10) {
        // Special case: one standard parallel
        n_ = std::sin(phi1);
    } else {
        n_ = std::log(std::cos(phi1) / std::cos(phi2))
           / std::log(std::tan(M_PI_4 + phi2 / 2.0)
                    / std::tan(M_PI_4 + phi1 / 2.0));
    }

    if (std::abs(n_) < 1e-10)
        throw std::domain_error("LCC: n ≈ 0; choose standard parallels away from the equator.");

    // Mapping radius at the standard parallel phi1
    F_ = (std::cos(phi1) * std::pow(std::tan(M_PI_4 + phi1 / 2.0), n_)) / n_;

    // Polar distance from projection origin phi0
    rho0_ = R_ * F_ / std::pow(std::tan(M_PI_4 + phi0_ / 2.0), n_);
}

std::pair<double, double> LCCProjection::toXY(double lon, double lat) const {
    double rho   = getRho(lat);
    double theta = n_ * wrapAngle(lon - lambda0_);
    return { R_ * rho * std::sin(theta),
             rho0_ - R_ * rho * std::cos(theta) };
}

std::pair<double, double> LCCProjection::toLonLat(double x, double y) const {
    double x_scaled = x / R_;
    double y_scaled = y / R_;

    double rho_inv = std::copysign(
        std::hypot(x_scaled, rho0_ / R_ - y_scaled), n_);

    double theta_inv = std::atan2(x_scaled,
                                  rho0_ / R_ - y_scaled);

    double lat = 2.0 * std::atan(
                     std::pow(F_ / rho_inv, 1.0 / n_)) - M_PI_2;
    double lon = theta_inv / n_ + lambda0_;

    return { lon, lat };
}

LCCProjection::Bounds LCCProjection::computeBounds(double lonMin, double lonMax, double latMin, double latMax, int samples) const {
    double xMin =  1e300, xMax = -1e300;
    double yMin =  1e300, yMax = -1e300;

    auto sample = [&](double lon, double lat) {
        auto [x, y] = toXY(lon, lat);
        xMin = std::min(xMin, x);  xMax = std::max(xMax, x);
        yMin = std::min(yMin, y);  yMax = std::max(yMax, y);
    };

    // Walk the four edges of the geographic bounding box
    for (int i = 0; i <= samples; ++i) {
        double t   = static_cast<double>(i) / samples;
        double lon = lonMin + t * (lonMax - lonMin);
        double lat = latMin + t * (latMax - latMin);
        sample(lon, latMin);
        sample(lon, latMax);
        sample(lonMin, lat);
        sample(lonMax, lat);
    }
    return { xMin, xMax, yMin, yMax };
}

double LCCProjection::scaleFactorLCC(double latRad) const {
    double t   = std::tan(M_PI_4 + latRad / 2.0);
    double rho = R_ * F_ / std::pow(t, n_);
    return (n_ * rho) / (R_ * std::cos(latRad));
    // Returns dimensionless k; real_distance = map_distance / k
    // Or: map_units_per_metre = k / R_
}


double LCCProjection::yardstickLength(double x0, double y0, double x1, double y1, int N) const {
    //AI generated
    double length = 0.0;
    double prevX = x0, prevY = y0;
    auto [lon0, lat0] = toLonLat(x0, y0);

    for (int i = 1; i <= N; ++i) {
        double t    = static_cast<double>(i) / N;
        double x    = x0 + t * (x1 - x0);
        double y    = y0 + t * (y1 - y0);
        auto [lon, lat] = toLonLat(x, y);

        double ds   = std::hypot(x - prevX, y - prevY);  // map-space segment length
        double k    = scaleFactorLCC(lat);
        length     += ds / k;              // real-world metres (if R_ in metres)

        prevX = x; prevY = y;
    }
    return length;  // divide by 1000 for km
}
