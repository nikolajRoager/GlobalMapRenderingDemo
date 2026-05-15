//
// AI generated 4/19/26.
//

#ifndef LCCPROJECTION_LCCPROJECTION_H
#define LCCPROJECTION_LCCPROJECTION_H

#include <cmath>
#include <stdexcept>
#include <utility>

/**
 * Lambert Conformal Conic (LCC) Projection
 *
 * Parameters:
 *   lambda0 - central meridian (longitude of projection centre, radians)
 *   phi0    - latitude of projection origin (radians)
 *   phi1    - first standard parallel (radians)
 *   phi2    - second standard parallel (radians)
 *   R       - sphere radius (metres, or 1.0 for unit sphere)
 *
 * All angles in RADIANS unless noted.
 */
class LCCProjection {
public:
    explicit LCCProjection(double lambda0=0.0, double phi0=deg2rad(45.0),
                  double phi1=deg2rad(20.0),   double phi2=deg2rad(60.0),
                  double R = 1.0);

    /// Forward projection: (lon, lat) → (x, y)   [all angles in radians]
    [[nodiscard]] std::pair<double, double> toXY(double lon, double lat) const;

    /// Inverse projection: (x, y) → (lon, lat)   [returns radians]
    [[nodiscard]] std::pair<double, double> toLonLat(double x, double y) const;

    /// Bounding box of the visible projection area
    ///
    /// The LCC projection maps the sphere to an annular sector.  The true
    /// mathematical extent is infinite near the south pole (for n > 0).
    /// This method returns a practical bounding box by sampling the boundary
    /// of a caller-supplied geographic bounding box.
    ///
    /// lon_min/max, lat_min/max in radians.
    struct Bounds { double xMin, xMax, yMin, yMax; };

    [[nodiscard]] Bounds computeBounds(double lonMin, double lonMax,
                         double latMin, double latMax,
                         int    samples = 256) const;

    /// Convenience: degrees in, Bounds in projection units
    [[nodiscard]] Bounds computeBoundsDeg(double lonMinDeg, double lonMaxDeg,
                            double latMinDeg, double latMaxDeg,
                            int    samples = 256) const
    {
        return computeBounds(deg2rad(lonMinDeg), deg2rad(lonMaxDeg),
                             deg2rad(latMinDeg), deg2rad(latMaxDeg),
                             samples);
    }

    /// Convenience wrappers: degrees ↔ projection units
    [[nodiscard]] std::pair<double, double> toXYDeg(double lonDeg, double latDeg) const
    { return toXY(deg2rad(lonDeg), deg2rad(latDeg)); }

    [[nodiscard]] std::pair<double, double> toLonLatDeg(double x, double y) const
    {
        auto [lon, lat] = toLonLat(x, y);
        return { rad2deg(lon), rad2deg(lat) };
    }

    [[nodiscard]] double scaleFactorLCC(double latRad) const;

    // -----------------------------------------------------------------------
    // Accessors
    // -----------------------------------------------------------------------
    [[nodiscard]] double getN()     const { return n_;     }
    [[nodiscard]] double getF()     const { return F_;     }
    [[nodiscard]] double getRho0()  const { return rho0_;  }
    [[nodiscard]] double getR()     const { return R_;     }

    static double deg2rad(double d) { return d * M_PI / 180.0; }
    static double rad2deg(double r) { return r * 180.0 / M_PI; }

    [[nodiscard]] double convergence(double lonRad) const {
        return n_ * wrapAngle(lonRad - lambda0_);
    }

    ///Get length in meters between two points in a straight line ON THE MAP, NOT GREAT CIRCLE!!!
    [[nodiscard]] double yardstickLength(double x0, double y0, double x1, double y1, int N = 64) const;

private:
    double lambda0_, phi0_, R_;
    double n_, F_, rho0_;

    // Cone radius at latitude phi
    [[nodiscard]] double getRho(double phi) const
    { return F_ / std::pow(std::tan(M_PI_4 + phi / 2.0), n_); }

    // Wrap angle to (−π, π]
    static double wrapAngle(double a) {
        while (a >  M_PI) a -= 2.0 * M_PI;
        while (a < -M_PI) a += 2.0 * M_PI;
        return a;
    }
};



#endif //LCCPROJECTION_LCCPROJECTION_H