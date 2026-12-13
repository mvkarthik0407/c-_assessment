#include "CoordinateMapper.h"
#include <algorithm>
#include <cmath>
#include <limits>

CoordinateMapper::CoordinateMapper()
    : _originX(0.0)
    , _originY(0.0)
    , _spacing(1.0)
{
}

void CoordinateMapper::configure(int canvasWidth, int canvasHeight, int rows, int cols, double marginRatio)
{
    if (canvasWidth <= 0 || canvasHeight <= 0 || rows <= 1 || cols <= 1) {
        _originX = 0.0;
        _originY = 0.0;
        _spacing = 1.0;
        return;
    }

    const double minDim = static_cast<double>(std::min(canvasWidth, canvasHeight));
    const double margin = minDim * marginRatio;
    const double usableWidth = std::max(1.0, static_cast<double>(canvasWidth) - 2.0 * margin);
    const double usableHeight = std::max(1.0, static_cast<double>(canvasHeight) - 2.0 * margin);

    const double spacingX = usableWidth / static_cast<double>(cols - 1);
    const double spacingY = usableHeight / static_cast<double>(rows - 1);
    _spacing = std::min(spacingX, spacingY);

    const double totalGridWidth = _spacing * static_cast<double>(cols - 1);
    const double totalGridHeight = _spacing * static_cast<double>(rows - 1);

    // Center the square grid symmetrically in the canvas.
    _originX = 0.5 * (static_cast<double>(canvasWidth) - totalGridWidth);
    _originY = 0.5 * (static_cast<double>(canvasHeight) - totalGridHeight);
}

Point2D CoordinateMapper::gridToCanvas(double gridX, double gridY) const
{
    return Point2D(_originX + gridX * _spacing, _originY + gridY * _spacing);
}

Point2D CoordinateMapper::canvasToGrid(double canvasX, double canvasY) const
{
    return Point2D((canvasX - _originX) / _spacing, (canvasY - _originY) / _spacing);
}

double CoordinateMapper::gridRadiusToCanvas(double gridRadius) const
{
    return gridRadius * _spacing;
}

double CoordinateMapper::canvasRadiusToGrid(double canvasRadius) const
{
    return canvasRadius / _spacing;
}

int CoordinateMapper::findNearestGridPoint(double canvasX, double canvasY, const GridModel& grid,
                                           double maxDistanceFactor) const
{
    const int count = grid.totalPoints();
    if (count <= 0 || _spacing <= 0.0) {
        return -1;
    }

    const Point2D clickPos(canvasX, canvasY);
    const double maxDist = maxDistanceFactor * _spacing;
    const double maxDistSq = maxDist * maxDist;

    int bestIndex = -1;
    double bestDistSq = std::numeric_limits<double>::max();

    for (int i = 0; i < count; ++i) {
        const GridModel::PointState& pt = grid.pointAt(i);
        const Point2D canvasPt = gridToCanvas(static_cast<double>(pt.col), static_cast<double>(pt.row));
        const double distSq = GeometryUtils::distanceSquared(clickPos, canvasPt);
        if (distSq < bestDistSq) {
            bestDistSq = distSq;
            bestIndex = i;
        }
    }

    if (bestIndex >= 0 && bestDistSq <= maxDistSq) {
        return bestIndex;
    }
    return -1;
}
