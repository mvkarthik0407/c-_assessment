#include "CoordinateMapper.h"
#include "GeometryUtils.h"
#include "GridModel.h"
#include "CircleRasterizer.h"
#include "CircleFitter.h"
#include "EllipseFitter.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#define CHECK(cond) \
    do { \
        if (!(cond)) { \
            std::cerr << "CHECK FAILED at line " << __LINE__ << ": " #cond << "\n"; \
            std::exit(1); \
        } \
    } while (false)

namespace
{
    constexpr double Pi = 3.14159265358979323846;

    bool approxEqual(double a, double b, double tol = 1e-6)
    {
        return std::abs(a - b) <= tol;
    }

    // Angular equivalence modulo pi (since an ellipse's major axis is undirected).
    bool approxAngleModPi(double a, double b, double tol = 1e-4)
    {
        double diff = std::fmod(std::abs(a - b), Pi);
        if (diff > 0.5 * Pi) {
            diff = Pi - diff;
        }
        return diff <= tol;
    }

    void testGridModel()
    {
        GridModel grid;
        CHECK(grid.rows() == 20 && grid.cols() == 20);
        CHECK(grid.totalPoints() == 400);
        CHECK(grid.selectedCount() == 0);

        for (int i = 0; i < 400; ++i) {
            CHECK(!grid.pointAt(i).selected);
        }

        CHECK(grid.toggleSelected(42) == true);
        CHECK(grid.pointAt(42).selected);
        CHECK(grid.selectedCount() == 1);

        CHECK(grid.toggleSelected(42) == false);
        CHECK(!grid.pointAt(42).selected);
        CHECK(grid.selectedCount() == 0);

        grid.setSelected(3, 5, true);
        const std::vector<Point2D> pts = grid.getSelectedLogicalPoints();
        CHECK(pts.size() == 1);
        CHECK(approxEqual(pts[0].x, 5.0) && approxEqual(pts[0].y, 3.0));

        grid.clearSelection();
        CHECK(grid.selectedCount() == 0);
        std::cout << "[PASS] GridModel tests\n";
    }

    void testCoordinateMapper()
    {
        GridModel grid;
        CoordinateMapper mapper;
        mapper.configure(500, 500, grid.rows(), grid.cols());

        const Point2D p0 = mapper.gridToCanvas(0.0, 0.0);
        const Point2D p19 = mapper.gridToCanvas(19.0, 19.0);
        CHECK(approxEqual(p0.x, 40.0) && approxEqual(p0.y, 40.0));
        CHECK(approxEqual(p19.x, 460.0) && approxEqual(p19.y, 460.0));

        // Continuous non-snapping round-trip.
        const Point2D nonGrid(253.75, 191.25);
        const Point2D g = mapper.canvasToGrid(nonGrid.x, nonGrid.y);
        const Point2D back = mapper.gridToCanvas(g.x, g.y);
        CHECK(approxEqual(back.x, nonGrid.x, 1e-9));
        CHECK(approxEqual(back.y, nonGrid.y, 1e-9));

        // Hit-testing near point (row=5, col=7) vs midpoint gap.
        const Point2D p57 = mapper.gridToCanvas(7.0, 5.0);
        const int idx = mapper.findNearestGridPoint(p57.x + 2.0, p57.y - 2.0, grid);
        CHECK(idx == grid.toIndex(5, 7));

        const Point2D mid = mapper.gridToCanvas(7.5, 5.5);
        CHECK(mapper.findNearestGridPoint(mid.x, mid.y, grid) == -1);

        // Non-square window keeps isotropic spacing.
        mapper.configure(800, 400, grid.rows(), grid.cols());
        const Point2D rect0 = mapper.gridToCanvas(0.0, 0.0);
        const Point2D rect1 = mapper.gridToCanvas(1.0, 1.0);
        CHECK(approxEqual(rect1.x - rect0.x, rect1.y - rect0.y));
        std::cout << "[PASS] CoordinateMapper tests\n";
    }

    void testCircleRasterizer()
    {
        GridModel grid;
        CircleRasterizer rasterizer;

        // 1. Standard non-integer center circle inside grid.
        const Circle2D c1(9.37, 10.62, 5.4, true);
        const RasterizationResult r1 = rasterizer.rasterize(c1, grid);
        CHECK(r1.hasValidBounds);
        CHECK(!r1.selectedIndices.empty());
        CHECK(r1.innerRadius <= r1.outerRadius);
        CHECK(r1.innerRadius >= c1.radius - 0.5 - 1e-9);
        CHECK(r1.outerRadius <= c1.radius + 0.5 + 1e-9);

        // Verify 360-degree angular coverage (no large angular gaps > 25 degrees).
        std::vector<double> angles;
        for (int idx : r1.selectedIndices) {
            const GridModel::PointState& pt = grid.pointAt(idx);
            angles.push_back(std::atan2(pt.row - c1.cy, pt.col - c1.cx));
        }
        std::sort(angles.begin(), angles.end());
        double maxGap = (angles.front() + 2.0 * Pi) - angles.back();
        for (size_t i = 1; i < angles.size(); ++i) {
            maxGap = std::max(maxGap, angles[i] - angles[i - 1]);
        }
        CHECK(maxGap < 0.45); // < ~26 degrees across 360 degrees.

        // 2. Circle near boundary.
        const RasterizationResult rBoundary = rasterizer.rasterize(Circle2D(0.2, 0.2, 3.5, true), grid);
        CHECK(rBoundary.hasValidBounds && !rBoundary.selectedIndices.empty());

        // 3. Tiny sub-cell circle fallback.
        const RasterizationResult rTiny = rasterizer.rasterize(Circle2D(5.5, 5.5, 0.2, true), grid);
        CHECK(rTiny.hasValidBounds && rTiny.selectedIndices.size() == 4);

        // 4. Zero-radius and completely off-grid circles fail safely.
        const RasterizationResult rZero = rasterizer.rasterize(Circle2D(10.0, 10.0, 0.0, true), grid);
        CHECK(!rZero.hasValidBounds && rZero.selectedIndices.empty());

        const RasterizationResult rOffGrid = rasterizer.rasterize(Circle2D(-20.0, -20.0, 2.0, true), grid);
        CHECK(!rOffGrid.hasValidBounds && rOffGrid.selectedIndices.empty());

        std::cout << "[PASS] CircleRasterizer tests\n";
    }

    void testCircleFitter()
    {
        CircleFitter fitter;

        // Invalid inputs: 0, 1, 2 points.
        CHECK(fitter.fit({}).status == CircleFitStatus::InsufficientPoints);
        CHECK(fitter.fit({ {1.0, 2.0} }).status == CircleFitStatus::InsufficientPoints);
        CHECK(fitter.fit({ {1.0, 2.0}, {4.0, 5.0} }).status == CircleFitStatus::InsufficientPoints);

        // Repeated identical points.
        CHECK(fitter.fit({ {3.0, 4.0}, {3.0, 4.0}, {3.0, 4.0}, {3.0, 4.0} }).status ==
               CircleFitStatus::DegenerateOrCollinear);

        // Collinear horizontal, vertical, diagonal.
        CHECK(fitter.fit({ {1.0, 5.0}, {5.0, 5.0}, {12.0, 5.0} }).status ==
               CircleFitStatus::DegenerateOrCollinear);
        CHECK(fitter.fit({ {7.0, 0.0}, {7.0, 6.0}, {7.0, 19.0} }).status ==
               CircleFitStatus::DegenerateOrCollinear);
        CHECK(fitter.fit({ {1.0, 1.0}, {5.0, 5.0}, {10.0, 10.0}, {14.0, 14.0} }).status ==
               CircleFitStatus::DegenerateOrCollinear);

        // Nearly collinear points (numerical instability).
        const CircleFitResult nearCol = fitter.fit({ {0.0, 0.0}, {5.0, 1e-7}, {10.0, 0.0} });
        CHECK(nearCol.status != CircleFitStatus::Success);

        // Exact circle points (non-integer center and radius).
        std::vector<Point2D> exactPts;
        const double trueCx = 8.75, trueCy = 11.25, trueR = 4.6;
        for (int i = 0; i < 12; ++i) {
            const double ang = 2.0 * Pi * i / 12.0;
            exactPts.emplace_back(trueCx + trueR * std::cos(ang), trueCy + trueR * std::sin(ang));
        }
        const CircleFitResult exactRes = fitter.fit(exactPts);
        CHECK(exactRes.status == CircleFitStatus::Success);
        CHECK(approxEqual(exactRes.circle.cx, trueCx, 1e-9));
        CHECK(approxEqual(exactRes.circle.cy, trueCy, 1e-9));
        CHECK(approxEqual(exactRes.circle.radius, trueR, 1e-9));
        CHECK(exactRes.rmsError < 1e-9);

        // Discrete 20x20 grid points lying exactly on (10, 10), r = 5.
        const std::vector<Point2D> pythagoreanPts = {
            {10, 5}, {15, 10}, {10, 15}, {5, 10},
            {13, 14}, {14, 13}, {7, 6}, {6, 13}
        };
        const CircleFitResult gridRes = fitter.fit(pythagoreanPts);
        CHECK(gridRes.status == CircleFitStatus::Success);
        CHECK(approxEqual(gridRes.circle.cx, 10.0, 1e-9));
        CHECK(approxEqual(gridRes.circle.cy, 10.0, 1e-9));
        CHECK(approxEqual(gridRes.circle.radius, 5.0, 1e-9));

        std::cout << "[PASS] CircleFitter tests\n";
    }

    void testEllipseFitter()
    {
        EllipseFitter fitter;

        // Invalid inputs: < 5 points, repeated, collinear.
        CHECK(fitter.fit({}).status == EllipseFitStatus::InsufficientPoints);
        CHECK(fitter.fit({ {0,0}, {1,0}, {0,1}, {1,1} }).status == EllipseFitStatus::InsufficientPoints);
        CHECK(fitter.fit({ {1,1}, {2,2}, {3,3}, {4,4}, {5,5} }).status ==
               EllipseFitStatus::DegenerateOrCollinear);
        CHECK(fitter.fit({ {4,4}, {4,4}, {4,4}, {4,4}, {4,4} }).status ==
               EllipseFitStatus::DegenerateOrCollinear);

        auto generateEllipsePoints = [](double cx, double cy, double a, double b, double theta, int n) {
            std::vector<Point2D> pts;
            const double ct = std::cos(theta);
            const double st = std::sin(theta);
            for (int i = 0; i < n; ++i) {
                const double t = 2.0 * Pi * i / n + 0.13;
                const double lx = a * std::cos(t);
                const double ly = b * std::sin(t);
                pts.emplace_back(cx + lx * ct - ly * st, cy + lx * st + ly * ct);
            }
            return pts;
        };

        // 1. Horizontal ellipse.
        {
            const auto pts = generateEllipsePoints(9.5, 10.0, 6.0, 3.0, 0.0, 14);
            const EllipseFitResult res = fitter.fit(pts);
            CHECK(res.status == EllipseFitStatus::Success);
            CHECK(approxEqual(res.ellipse.cx, 9.5, 1e-6));
            CHECK(approxEqual(res.ellipse.cy, 10.0, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMajor, 6.0, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMinor, 3.0, 1e-6));
            CHECK(approxAngleModPi(res.ellipse.angleRad, 0.0, 1e-5));
        }

        // 2. Vertical ellipse (major axis along Y, theta = pi/2).
        {
            const auto pts = generateEllipsePoints(8.0, 9.5, 7.0, 2.5, Pi / 2.0, 12);
            const EllipseFitResult res = fitter.fit(pts);
            CHECK(res.status == EllipseFitStatus::Success);
            CHECK(approxEqual(res.ellipse.cx, 8.0, 1e-6));
            CHECK(approxEqual(res.ellipse.cy, 9.5, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMajor, 7.0, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMinor, 2.5, 1e-6));
            CHECK(approxAngleModPi(res.ellipse.angleRad, Pi / 2.0, 1e-5));
        }

        // 3. Rotated ellipse (35 degrees).
        {
            const double theta = 35.0 * Pi / 180.0;
            const auto pts = generateEllipsePoints(10.2, 8.8, 6.5, 2.8, theta, 16);
            const EllipseFitResult res = fitter.fit(pts);
            CHECK(res.status == EllipseFitStatus::Success);
            CHECK(approxEqual(res.ellipse.cx, 10.2, 1e-6));
            CHECK(approxEqual(res.ellipse.cy, 8.8, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMajor, 6.5, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMinor, 2.8, 1e-6));
            CHECK(approxAngleModPi(res.ellipse.angleRad, theta, 1e-5));
        }

        // 4. Nearly circular ellipse.
        {
            const auto pts = generateEllipsePoints(10.0, 10.0, 5.05, 4.95, 0.4, 12);
            const EllipseFitResult res = fitter.fit(pts);
            CHECK(res.status == EllipseFitStatus::Success);
            CHECK(approxEqual(res.ellipse.cx, 10.0, 1e-6));
            CHECK(approxEqual(res.ellipse.cy, 10.0, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMajor, 5.05, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMinor, 4.95, 1e-6));
        }

        // 5. Exact circle passed to EllipseFitter.
        {
            const auto pts = generateEllipsePoints(10.0, 10.0, 5.0, 5.0, 0.0, 10);
            const EllipseFitResult res = fitter.fit(pts);
            CHECK(res.status == EllipseFitStatus::Success);
            CHECK(approxEqual(res.ellipse.cx, 10.0, 1e-6));
            CHECK(approxEqual(res.ellipse.cy, 10.0, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMajor, 5.0, 1e-6));
            CHECK(approxEqual(res.ellipse.semiMinor, 5.0, 1e-6));
        }

        // 6. Discrete 20x20 grid points approximating a tilted ellipse.
        {
            const std::vector<Point2D> discretePts = {
                {5, 9}, {6, 7}, {8, 6}, {11, 6}, {13, 7},
                {14, 9}, {13, 11}, {11, 12}, {8, 12}, {6, 11}
            };
            const EllipseFitResult res = fitter.fit(discretePts);
            CHECK(res.status == EllipseFitStatus::Success);
            CHECK(std::isfinite(res.ellipse.cx) && std::isfinite(res.ellipse.cy));
            CHECK(res.ellipse.semiMajor > res.ellipse.semiMinor);
            CHECK(res.rmsAlgebraicError < 0.1);
        }

        // 7. Poorly distributed points (L-shape / hyperbola-like).
        {
            const std::vector<Point2D> poorPts = {
                {2.0, 2.0}, {4.0, 2.0}, {6.0, 2.0}, {2.0, 4.0}, {2.0, 6.0}
            };
            const EllipseFitResult res = fitter.fit(poorPts);
            // Must not produce NaN/Inf regardless of whether rejected or regularized.
            if (res.status == EllipseFitStatus::Success) {
                CHECK(std::isfinite(res.ellipse.cx) && std::isfinite(res.ellipse.cy));
                CHECK(std::isfinite(res.ellipse.semiMajor) && res.ellipse.semiMajor > 0.0);
                CHECK(std::isfinite(res.ellipse.semiMinor) && res.ellipse.semiMinor > 0.0);
            }
        }

        std::cout << "[PASS] EllipseFitter tests\n";
    }
}

int main()
{
    testGridModel();
    testCoordinateMapper();
    testCircleRasterizer();
    testCircleFitter();
    testEllipseFitter();
    std::cout << "ALL UNIT TESTS PASSED.\n";
    return 0;
}
