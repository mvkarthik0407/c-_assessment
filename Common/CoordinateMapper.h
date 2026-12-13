#ifndef CoordinateMapper_h
#define CoordinateMapper_h

#include "GeometryUtils.h"
#include "GridModel.h"

//! Maps between continuous logical grid coordinates [0, cols-1] x [0, rows-1]
//! and canvas pixel coordinates [0, width] x [0, height].
//! Uses isotropic spacing so geometric circles remain true circles in both spaces.
class CoordinateMapper
{
public:
    static constexpr double DefaultMarginRatio = 0.08;
    static constexpr double DefaultClickThresholdFactor = 0.45;

    CoordinateMapper();

    //! Recompute mapping parameters for a new canvas size and grid dimensions.
    void configure(int canvasWidth, int canvasHeight, int rows, int cols,
                   double marginRatio = DefaultMarginRatio);

    //! Convert logical grid coordinates (gridX = col, gridY = row) to canvas pixels.
    Point2D gridToCanvas(double gridX, double gridY) const;
    //! Convert canvas pixel coordinates to continuous logical grid coordinates (no snapping).
    Point2D canvasToGrid(double canvasX, double canvasY) const;

    //! Convert a radius in logical grid units to canvas pixels.
    double gridRadiusToCanvas(double gridRadius) const;
    //! Convert a radius in canvas pixels to logical grid units.
    double canvasRadiusToGrid(double canvasRadius) const;

    //! Identify the nearest grid point to a canvas pixel position.
    //! \return Linear point index [0, totalPoints - 1], or -1 if farther than threshold.
    int findNearestGridPoint(double canvasX, double canvasY, const GridModel& grid,
                             double maxDistanceFactor = DefaultClickThresholdFactor) const;

    double spacing() const { return _spacing; }
    double originX() const { return _originX; }
    double originY() const { return _originY; }

private:
    double _originX;
    double _originY;
    double _spacing;
};

#endif // CoordinateMapper_h
