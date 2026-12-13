#include "EllipseFitter.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    GeometryUtils::Matrix3x3 multiply3x3(const GeometryUtils::Matrix3x3& A,
                                         const GeometryUtils::Matrix3x3& B)
    {
        GeometryUtils::Matrix3x3 out = {{
            {{ 0.0, 0.0, 0.0 }},
            {{ 0.0, 0.0, 0.0 }},
            {{ 0.0, 0.0, 0.0 }}
        }};
        for (int i = 0; i < 3; ++i) {
            for (int k = 0; k < 3; ++k) {
                const double aik = A[i][k];
                for (int j = 0; j < 3; ++j) {
                    out[i][j] += aik * B[k][j];
                }
            }
        }
        return out;
    }

    GeometryUtils::Vector3 multiplyMatVec3(const GeometryUtils::Matrix3x3& A,
                                           const GeometryUtils::Vector3& v)
    {
        return {
            A[0][0] * v[0] + A[0][1] * v[1] + A[0][2] * v[2],
            A[1][0] * v[0] + A[1][1] * v[1] + A[1][2] * v[2],
            A[2][0] * v[0] + A[2][1] * v[1] + A[2][2] * v[2]
        };
    }

    double dot3(const GeometryUtils::Vector3& a, const GeometryUtils::Vector3& b)
    {
        return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
    }

    double ellipseConstraintValue(const GeometryUtils::Vector3& a1)
    {
        return 4.0 * a1[0] * a1[2] - a1[1] * a1[1];
    }
}

EllipseFitResult EllipseFitter::fit(const std::vector<Point2D>& points) const
{
    EllipseFitResult result;

    if (points.empty()) {
        result.status = EllipseFitStatus::InsufficientPoints;
        result.message = "No points selected. Select at least 5 non-collinear points.";
        return result;
    }
    if (points.size() < 5) {
        result.status = EllipseFitStatus::InsufficientPoints;
        result.message = "Insufficient points (" + std::to_string(points.size()) +
                         "). Select at least 5 non-collinear points.";
        return result;
    }

    const double n = static_cast<double>(points.size());

    // 1. Center and normalize coordinates to unit RMS spread for numerical stability.
    double sumX = 0.0;
    double sumY = 0.0;
    for (const Point2D& pt : points) {
        if (!std::isfinite(pt.x) || !std::isfinite(pt.y)) {
            result.status = EllipseFitStatus::UnstableFit;
            result.message = "Input contains non-finite coordinates.";
            return result;
        }
        sumX += pt.x;
        sumY += pt.y;
    }
    const double meanX = sumX / n;
    const double meanY = sumY / n;

    double sumSqRadius = 0.0;
    for (const Point2D& pt : points) {
        const double u = pt.x - meanX;
        const double v = pt.y - meanY;
        sumSqRadius += u * u + v * v;
    }

    const double scale = std::sqrt(sumSqRadius / n);
    if (!std::isfinite(scale) || scale <= 1e-10) {
        result.status = EllipseFitStatus::DegenerateOrCollinear;
        result.message = "Points coincide or have zero spatial spread; cannot fit an ellipse.";
        return result;
    }

    // 2. Accumulate block scatter matrices S1 (D1^T D1), S2 (D1^T D2), S3 (D2^T D2)
    //    where D1 = [x^2, x*y, y^2] and D2 = [x, y, 1] in normalized coordinates.
    GeometryUtils::Matrix3x3 S1 = {{ {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}} }};
    GeometryUtils::Matrix3x3 S2 = {{ {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}} }};
    GeometryUtils::Matrix3x3 S3 = {{ {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}} }};

    for (const Point2D& pt : points) {
        const double x = (pt.x - meanX) / scale;
        const double y = (pt.y - meanY) / scale;

        const double d1[3] = { x * x, x * y, y * y };
        const double d2[3] = { x, y, 1.0 };

        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j) {
                S1[i][j] += d1[i] * d1[j];
                S2[i][j] += d1[i] * d2[j];
                S3[i][j] += d2[i] * d2[j];
            }
        }
    }

    // Check collinearity from the 2x2 centered scatter sub-block of S3.
    const double trace2 = S3[0][0] + S3[1][1];
    const double det2 = S3[0][0] * S3[1][1] - S3[0][1] * S3[0][1];
    if (det2 <= 1e-9 * trace2 * trace2) {
        result.status = EllipseFitStatus::DegenerateOrCollinear;
        result.message = "Selected points are collinear or nearly collinear; cannot fit an ellipse.";
        return result;
    }

    GeometryUtils::Matrix3x3 S3Inv;
    if (!GeometryUtils::invertMatrix3x3(S3, S3Inv)) {
        result.status = EllipseFitStatus::DegenerateOrCollinear;
        result.message = "Point configuration is degenerate or collinear.";
        return result;
    }

    // 3. Compute reduced 3x3 scatter matrix M = S1 - S2 * S3^{-1} * S2^T.
    GeometryUtils::Matrix3x3 S2T;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            S2T[i][j] = S2[j][i];
        }
    }
    GeometryUtils::Matrix3x3 T = multiply3x3(S3Inv, S2T);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            T[i][j] = -T[i][j];
        }
    }
    const GeometryUtils::Matrix3x3 S2T_prod = multiply3x3(S2, T);

    GeometryUtils::Matrix3x3 M;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            M[i][j] = S1[i][j] + S2T_prod[i][j];
        }
    }
    // Enforce exact symmetry on M.
    for (int i = 0; i < 3; ++i) {
        for (int j = i + 1; j < 3; ++j) {
            const double avg = 0.5 * (M[i][j] + M[j][i]);
            M[i][j] = M[j][i] = avg;
        }
    }

    // 4. Solve generalized eigenproblem M * a1 = lambda * C1 * a1 via symmetric reduction:
    //    Diagonalize M = V * D * V^T, form B = M^{1/2} * C1^{-1} * M^{1/2}, and diagonalize B.
    GeometryUtils::Vector3 evalsM;
    GeometryUtils::Matrix3x3 evecsM;
    GeometryUtils::jacobiEigen3x3(M, evalsM, evecsM);

    const double maxEigM = evalsM[2];
    bool foundExact = false;
    GeometryUtils::Vector3 bestA1 = { 0.0, 0.0, 0.0 };

    if (maxEigM <= 1e-14) {
        // Points do not determine a unique conic (e.g., all collapsed onto two lines or < 5 distinct).
        result.status = EllipseFitStatus::DegenerateOrCollinear;
        result.message = "Point configuration is degenerate and cannot determine an ellipse.";
        return result;
    }

    // Check if an exact noiseless ellipse lies in the nullspace of M.
    if (evalsM[0] <= 1e-11 * maxEigM) {
        const GeometryUtils::Vector3 v0 = { evecsM[0][0], evecsM[1][0], evecsM[2][0] };
        if (ellipseConstraintValue(v0) > 1e-10) {
            bestA1 = v0;
            foundExact = true;
        }
    }

    if (!foundExact) {
        GeometryUtils::Matrix3x3 mHalf = {{ {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}} }};
        GeometryUtils::Matrix3x3 mInvHalf = {{ {{0, 0, 0}}, {{0, 0, 0}}, {{0, 0, 0}} }};
        const double floorEig = 1e-12 * maxEigM;

        for (int k = 0; k < 3; ++k) {
            const double dk = std::max(evalsM[k], floorEig);
            const double sq = std::sqrt(dk);
            const double invSq = 1.0 / sq;
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j) {
                    const double outer = evecsM[i][k] * evecsM[j][k];
                    mHalf[i][j] += sq * outer;
                    mInvHalf[i][j] += invSq * outer;
                }
            }
        }

        static const GeometryUtils::Matrix3x3 C1Inv = {{
            {{ 0.0,  0.0, 0.5 }},
            {{ 0.0, -1.0, 0.0 }},
            {{ 0.5,  0.0, 0.0 }}
        }};

        GeometryUtils::Matrix3x3 B = multiply3x3(mHalf, multiply3x3(C1Inv, mHalf));
        for (int i = 0; i < 3; ++i) {
            for (int j = i + 1; j < 3; ++j) {
                const double avg = 0.5 * (B[i][j] + B[j][i]);
                B[i][j] = B[j][i] = avg;
            }
        }

        GeometryUtils::Vector3 evalsB;
        GeometryUtils::Matrix3x3 evecsB;
        GeometryUtils::jacobiEigen3x3(B, evalsB, evecsB);

        // Select the eigenvector satisfying 4*a*c - b^2 > 0 with minimum normalized residual.
        bool foundCandidate = false;
        double bestObjective = std::numeric_limits<double>::max();
        for (int k = 0; k < 3; ++k) {
            const GeometryUtils::Vector3 w = { evecsB[0][k], evecsB[1][k], evecsB[2][k] };
            const GeometryUtils::Vector3 a1 = multiplyMatVec3(mInvHalf, w);
            const double constraint = ellipseConstraintValue(a1);
            if (constraint > 1e-12) {
                const double obj = dot3(a1, multiplyMatVec3(M, a1)) / constraint;
                if (obj < bestObjective) {
                    bestObjective = obj;
                    bestA1 = a1;
                    foundCandidate = true;
                }
            }
        }

        if (!foundCandidate) {
            result.status = EllipseFitStatus::DegenerateOrCollinear;
            result.message = "Selected points do not yield a valid ellipse.";
            return result;
        }
    }

    // 5. Recover linear conic coefficients a2 = T * a1 in normalized space.
    const GeometryUtils::Vector3 a2 = multiplyMatVec3(T, bestA1);

    // Ensure a > 0 (since 4*a*c - b^2 > 0, a and c share the same sign).
    double an = bestA1[0];
    double bn = bestA1[1];
    double cn = bestA1[2];
    double dn = a2[0];
    double en = a2[1];
    double fn = a2[2];
    if (an < 0.0) {
        an = -an; bn = -bn; cn = -cn;
        dn = -dn; en = -en; fn = -fn;
    }

    // 6. Map conic to centered un-scaled coordinates (u, v) = (x - meanX, y - meanY)
    //    to avoid catastrophic cancellation when extracting geometric parameters.
    const double invS = 1.0 / scale;
    const double invS2 = invS * invS;
    const double a = an * invS2;
    const double b = bn * invS2;
    const double c = cn * invS2;
    const double du = dn * invS;
    const double ev = en * invS;
    const double fuv = fn;

    const double disc = 4.0 * a * c - b * b;
    if (!std::isfinite(disc) || disc <= 1e-12 * (a + c) * (a + c)) {
        result.status = EllipseFitStatus::UnstableFit;
        result.message = "Conic is degenerate or too close to a parabola/line to form an ellipse.";
        return result;
    }

    const double uc = (b * ev - 2.0 * c * du) / disc;
    const double vc = (b * du - 2.0 * a * ev) / disc;
    const double fCenter = fuv + 0.5 * (du * uc + ev * vc);
    const double rhs = -fCenter;

    if (!std::isfinite(uc) || !std::isfinite(vc) || !std::isfinite(rhs) || rhs <= 1e-12) {
        result.status = EllipseFitStatus::UnstableFit;
        result.message = "Fitted conic does not form a real non-degenerate ellipse.";
        return result;
    }

    const double traceQ = a + c;
    const double diffQ = a - c;
    const double eigDisc = std::hypot(diffQ, b);
    const double lambdaMinor = 0.5 * (traceQ - eigDisc); // Smaller eigenvalue => major axis.
    const double lambdaMajor = 0.5 * (traceQ + eigDisc); // Larger eigenvalue  => minor axis.

    if (lambdaMinor <= 1e-14 || lambdaMajor <= 1e-14) {
        result.status = EllipseFitStatus::UnstableFit;
        result.message = "Ellipse semi-axis eigenvalues are invalid.";
        return result;
    }

    const double semiMajor = std::sqrt(rhs / lambdaMinor);
    const double semiMinor = std::sqrt(rhs / lambdaMajor);
    const double angleRad = 0.5 * std::atan2(-b, c - a);

    const double cx = meanX + uc;
    const double cy = meanY + vc;

    if (!std::isfinite(cx) || !std::isfinite(cy) ||
        !std::isfinite(semiMajor) || !std::isfinite(semiMinor) || !std::isfinite(angleRad) ||
        semiMajor <= 1e-8 || semiMinor <= 1e-8 || semiMajor > 100.0 * scale) {
        result.status = EllipseFitStatus::UnstableFit;
        result.message = "Fitted ellipse parameters are numerically unstable or unbounded.";
        return result;
    }

    // 7. Compute RMS normalized algebraic residual for diagnostics.
    double sumSqAlg = 0.0;
    const double normFactor = std::hypot(std::hypot(an, bn), cn);
    for (const Point2D& pt : points) {
        const double xn = (pt.x - meanX) / scale;
        const double yn = (pt.y - meanY) / scale;
        const double val = (an * xn * xn + bn * xn * yn + cn * yn * yn + dn * xn + en * yn + fn) /
                           (normFactor > 0.0 ? normFactor : 1.0);
        sumSqAlg += val * val;
    }

    result.ellipse = Ellipse2D(cx, cy, semiMajor, semiMinor, angleRad, true);
    result.status = EllipseFitStatus::Success;
    result.rmsAlgebraicError = std::sqrt(sumSqAlg / n);
    result.message = "Best-fit ellipse computed successfully.";
    return result;
}
