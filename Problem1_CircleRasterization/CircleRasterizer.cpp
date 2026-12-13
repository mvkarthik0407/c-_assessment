#include "CircleRasterizer.h"
#include <algorithm>
#include <cmath>
#include <limits>

RasterizationResult CircleRasterizer::rasterize(const Circle2D& circle, const GridModel& grid,
                                                double radialTolerance) const
{
    RasterizationResult result;
    if (!circle.valid || !std::isfinite(circle.cx) || !std::isfinite(circle.cy) ||
        !std::isfinite(circle.radius) || circle.radius <= 1e-6 || radialTolerance <= 0.0) {
        return result;
    }

    const Point2D center(circle.cx, circle.cy);
    const int count = grid.totalPoints();

    double minDistance = std::numeric_limits<double>::max();
    double maxDistance = 0.0;

    // Primary pass: select every grid point whose radial error |d - r| <= 0.5 grid units.
    // By the triangle inequality, every horizontal/vertical grid-line crossing has a nearest
    // grid point within 0.5 units of the circumference, ensuring a gap-free 8-connected ring.
    for (int i = 0; i < count; ++i) {
        const GridModel::PointState& pt = grid.pointAt(i);
        const Point2D gridPos(static_cast<double>(pt.col), static_cast<double>(pt.row));
        const double dist = GeometryUtils::distance(gridPos, center);
        const double radialError = std::abs(dist - circle.radius);

        if (radialError <= radialTolerance) {
            result.selectedIndices.push_back(i);
            minDistance = std::min(minDistance, dist);
            maxDistance = std::max(maxDistance, dist);
        }
    }

    // Fallback for tiny circles (radius < ~0.707) located inside a single grid cell:
    // highlight the nearest lattice point(s) if the circle lies within one half-cell diagonal.
    if (result.selectedIndices.empty()) {
        double bestError = std::numeric_limits<double>::max();
        for (int i = 0; i < count; ++i) {
            const GridModel::PointState& pt = grid.pointAt(i);
            const Point2D gridPos(static_cast<double>(pt.col), static_cast<double>(pt.row));
            const double dist = GeometryUtils::distance(gridPos, center);
            const double radialError = std::abs(dist - circle.radius);
            bestError = std::min(bestError, radialError);
        }

        if (bestError <= FallbackMaxTolerance) {
            static constexpr double TieEpsilon = 1e-9;
            for (int i = 0; i < count; ++i) {
                const GridModel::PointState& pt = grid.pointAt(i);
                const Point2D gridPos(static_cast<double>(pt.col), static_cast<double>(pt.row));
                const double dist = GeometryUtils::distance(gridPos, center);
                const double radialError = std::abs(dist - circle.radius);
                if (radialError <= bestError + TieEpsilon) {
                    result.selectedIndices.push_back(i);
                    minDistance = std::min(minDistance, dist);
                    maxDistance = std::max(maxDistance, dist);
                }
            }
        }
    }

    if (!result.selectedIndices.empty()) {
        result.innerRadius = minDistance;
        result.outerRadius = maxDistance;
        result.hasValidBounds = true;
    }

    return result;
}
