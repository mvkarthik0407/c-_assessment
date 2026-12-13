#ifndef CircleRasterizer_h
#define CircleRasterizer_h

#include "GeometryUtils.h"
#include "GridModel.h"
#include <vector>

//! Result of rasterizing a continuous circle onto a discrete grid.
struct RasterizationResult
{
    std::vector<int> selectedIndices;
    double innerRadius;
    double outerRadius;
    bool hasValidBounds;

    RasterizationResult()
        : innerRadius(0.0)
        , outerRadius(0.0)
        , hasValidBounds(false)
    {
    }
};

//! Identifies the grid points that best represent a continuous circle circumference
//! and computes the bounding inner and outer radii around the original center.
class CircleRasterizer
{
public:
    static constexpr double DefaultRadialTolerance = 0.5;
    static constexpr double FallbackMaxTolerance = 0.75;

    //! Rasterize a continuous circle (defined in logical grid coordinates) onto the grid.
    //! \param circle           Continuous circle (center and radius in grid units).
    //! \param grid             Grid model supplying row/column lattice positions.
    //! \param radialTolerance  Maximum allowed |distance - radius| in grid units (default 0.5).
    RasterizationResult rasterize(const Circle2D& circle, const GridModel& grid,
                                  double radialTolerance = DefaultRadialTolerance) const;
};

#endif // CircleRasterizer_h
