#include "CircleFitter.h"
#include <cmath>

CircleFitResult CircleFitter::fit(const std::vector<Point2D>& points) const
{
    CircleFitResult result;

    if (points.empty()) {
        result.status = CircleFitStatus::InsufficientPoints;
        result.message = "No points selected. Select at least 3 non-collinear points.";
        return result;
    }
    if (points.size() < 3) {
        result.status = CircleFitStatus::InsufficientPoints;
        result.message = "Insufficient points (" + std::to_string(points.size()) +
                         "). Select at least 3 non-collinear points.";
        return result;
    }

    const double n = static_cast<double>(points.size());

    // 1. Compute centroid to center coordinates and improve numerical conditioning.
    double sumX = 0.0;
    double sumY = 0.0;
    for (const Point2D& pt : points) {
        if (!std::isfinite(pt.x) || !std::isfinite(pt.y)) {
            result.status = CircleFitStatus::UnstableFit;
            result.message = "Input contains non-finite coordinates.";
            return result;
        }
        sumX += pt.x;
        sumY += pt.y;
    }
    const double meanX = sumX / n;
    const double meanY = sumY / n;

    // 2. Accumulate centered moments for normal equations of u^2 + v^2 + A*u + B*v + C = 0.
    double suu = 0.0;
    double svv = 0.0;
    double suv = 0.0;
    double su = 0.0;
    double sv = 0.0;
    double suz = 0.0;
    double svz = 0.0;
    double sz = 0.0;

    for (const Point2D& pt : points) {
        const double u = pt.x - meanX;
        const double v = pt.y - meanY;
        const double z = u * u + v * v;

        suu += u * u;
        svv += v * v;
        suv += u * v;
        su += u;
        sv += v;
        suz += u * z;
        svz += v * z;
        sz += z;
    }

    const double trace = suu + svv;
    if (trace <= 1e-10 || !std::isfinite(trace)) {
        result.status = CircleFitStatus::DegenerateOrCollinear;
        result.message = "Points coincide or have zero spatial spread; cannot fit a circle.";
        return result;
    }

    // Scale-invariant collinearity check via normalized 2x2 scatter determinant.
    const double det2 = suu * svv - suv * suv;
    if (det2 <= 1e-9 * trace * trace) {
        result.status = CircleFitStatus::DegenerateOrCollinear;
        result.message = "Selected points are collinear or nearly collinear; cannot fit a valid circle.";
        return result;
    }

    // 3. Construct and solve the 3x3 least-squares normal equation system.
    const GeometryUtils::Matrix3x3 normalMatrix = {{
        {{ suu, suv, su }},
        {{ suv, svv, sv }},
        {{ su,  sv,  n  }}
    }};
    const GeometryUtils::Vector3 rhs = { -suz, -svz, -sz };
    GeometryUtils::Vector3 coeffs = { 0.0, 0.0, 0.0 };

    if (!GeometryUtils::solveLinearSystem3x3(normalMatrix, rhs, coeffs)) {
        result.status = CircleFitStatus::UnstableFit;
        result.message = "Linear system is singular or numerically unstable.";
        return result;
    }

    const double A = coeffs[0];
    const double B = coeffs[1];
    const double C = coeffs[2];

    const double radiusSq = 0.25 * (A * A + B * B) - C;
    if (!std::isfinite(radiusSq) || radiusSq <= 1e-10) {
        result.status = CircleFitStatus::UnstableFit;
        result.message = "Computed circle radius is non-positive or invalid.";
        return result;
    }

    const double cx = meanX - 0.5 * A;
    const double cy = meanY - 0.5 * B;
    const double radius = std::sqrt(radiusSq);

    const double rmsSpread = std::sqrt(trace / n);
    if (!std::isfinite(cx) || !std::isfinite(cy) || !std::isfinite(radius) ||
        radius > 500.0 * rmsSpread) {
        result.status = CircleFitStatus::UnstableFit;
        result.message = "Points are nearly collinear; fitted circle is numerically unstable.";
        return result;
    }

    // 4. Compute RMS radial residual for diagnostics.
    double sumSqResidual = 0.0;
    const Point2D center(cx, cy);
    for (const Point2D& pt : points) {
        const double err = GeometryUtils::distance(pt, center) - radius;
        sumSqResidual += err * err;
    }

    result.circle = Circle2D(cx, cy, radius, true);
    result.status = CircleFitStatus::Success;
    result.rmsError = std::sqrt(sumSqResidual / n);
    result.message = "Best-fit circle computed successfully.";
    return result;
}
