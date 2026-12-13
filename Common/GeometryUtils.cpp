#include "GeometryUtils.h"
#include <algorithm>
#include <cmath>

namespace GeometryUtils
{
    double distanceSquared(const Point2D& a, const Point2D& b)
    {
        const double dx = a.x - b.x;
        const double dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    double distance(const Point2D& a, const Point2D& b)
    {
        return std::hypot(a.x - b.x, a.y - b.y);
    }

    bool solveLinearSystem3x3(Matrix3x3 a, Vector3 b, Vector3& outX, double pivotTolerance)
    {
        // Track row scale factors so pivot checks are scale-invariant.
        double rowScale[3] = { 0.0, 0.0, 0.0 };
        for (int i = 0; i < 3; ++i) {
            double maxAbs = 0.0;
            for (int j = 0; j < 3; ++j) {
                maxAbs = std::max(maxAbs, std::abs(a[i][j]));
            }
            if (maxAbs <= 0.0 || !std::isfinite(maxAbs)) {
                return false;
            }
            rowScale[i] = maxAbs;
        }

        // Forward elimination with scaled partial pivoting.
        for (int col = 0; col < 3; ++col) {
            int bestRow = col;
            double bestRatio = std::abs(a[col][col]) / rowScale[col];
            for (int row = col + 1; row < 3; ++row) {
                const double ratio = std::abs(a[row][col]) / rowScale[row];
                if (ratio > bestRatio) {
                    bestRatio = ratio;
                    bestRow = row;
                }
            }

            if (bestRatio <= pivotTolerance || !std::isfinite(bestRatio)) {
                return false;
            }

            if (bestRow != col) {
                std::swap(a[col], a[bestRow]);
                std::swap(b[col], b[bestRow]);
                std::swap(rowScale[col], rowScale[bestRow]);
            }

            const double pivot = a[col][col];
            for (int row = col + 1; row < 3; ++row) {
                const double factor = a[row][col] / pivot;
                a[row][col] = 0.0;
                for (int k = col + 1; k < 3; ++k) {
                    a[row][k] -= factor * a[col][k];
                }
                b[row] -= factor * b[col];
            }
        }

        // Back substitution.
        for (int row = 2; row >= 0; --row) {
            double sum = b[row];
            for (int k = row + 1; k < 3; ++k) {
                sum -= a[row][k] * outX[k];
            }
            if (std::abs(a[row][row]) <= 0.0) {
                return false;
            }
            outX[row] = sum / a[row][row];
            if (!std::isfinite(outX[row])) {
                return false;
            }
        }
        return true;
    }

    bool invertMatrix3x3(Matrix3x3 a, Matrix3x3& outInv, double pivotTolerance)
    {
        outInv = {{
            {{ 1.0, 0.0, 0.0 }},
            {{ 0.0, 1.0, 0.0 }},
            {{ 0.0, 0.0, 1.0 }}
        }};

        double rowScale[3] = { 0.0, 0.0, 0.0 };
        for (int i = 0; i < 3; ++i) {
            double maxAbs = 0.0;
            for (int j = 0; j < 3; ++j) {
                maxAbs = std::max(maxAbs, std::abs(a[i][j]));
            }
            if (maxAbs <= 0.0 || !std::isfinite(maxAbs)) {
                return false;
            }
            rowScale[i] = maxAbs;
        }

        for (int col = 0; col < 3; ++col) {
            int bestRow = col;
            double bestRatio = std::abs(a[col][col]) / rowScale[col];
            for (int row = col + 1; row < 3; ++row) {
                const double ratio = std::abs(a[row][col]) / rowScale[row];
                if (ratio > bestRatio) {
                    bestRatio = ratio;
                    bestRow = row;
                }
            }

            if (bestRatio <= pivotTolerance || !std::isfinite(bestRatio)) {
                return false;
            }

            if (bestRow != col) {
                std::swap(a[col], a[bestRow]);
                std::swap(outInv[col], outInv[bestRow]);
                std::swap(rowScale[col], rowScale[bestRow]);
            }

            const double invPivot = 1.0 / a[col][col];
            for (int k = 0; k < 3; ++k) {
                a[col][k] *= invPivot;
                outInv[col][k] *= invPivot;
            }

            for (int row = 0; row < 3; ++row) {
                if (row == col) {
                    continue;
                }
                const double factor = a[row][col];
                if (factor == 0.0) {
                    continue;
                }
                for (int k = 0; k < 3; ++k) {
                    a[row][k] -= factor * a[col][k];
                    outInv[row][k] -= factor * outInv[col][k];
                }
            }
        }
        return true;
    }

    void jacobiEigen3x3(Matrix3x3 a, Vector3& outEigenvalues, Matrix3x3& outEigenvectors)
    {
        outEigenvectors = {{
            {{ 1.0, 0.0, 0.0 }},
            {{ 0.0, 1.0, 0.0 }},
            {{ 0.0, 0.0, 1.0 }}
        }};

        // Enforce exact symmetry on input copy.
        a[0][1] = a[1][0] = 0.5 * (a[0][1] + a[1][0]);
        a[0][2] = a[2][0] = 0.5 * (a[0][2] + a[2][0]);
        a[1][2] = a[2][1] = 0.5 * (a[1][2] + a[2][1]);

        static constexpr int MaxSweeps = 50;
        for (int sweep = 0; sweep < MaxSweeps; ++sweep) {
            // Find largest off-diagonal element.
            int p = 0;
            int q = 1;
            double maxOffDiag = std::abs(a[0][1]);
            if (std::abs(a[0][2]) > maxOffDiag) {
                p = 0; q = 2; maxOffDiag = std::abs(a[0][2]);
            }
            if (std::abs(a[1][2]) > maxOffDiag) {
                p = 1; q = 2; maxOffDiag = std::abs(a[1][2]);
            }

            const double scale = std::abs(a[0][0]) + std::abs(a[1][1]) + std::abs(a[2][2]);
            if (maxOffDiag <= 1e-15 * (scale > 0.0 ? scale : 1.0)) {
                break;
            }

            const double apq = a[p][q];
            const double tau = (a[q][q] - a[p][p]) / (2.0 * apq);
            const double t = (tau >= 0.0)
                ? (1.0 / (tau + std::sqrt(1.0 + tau * tau)))
                : (-1.0 / (-tau + std::sqrt(1.0 + tau * tau)));
            const double c = 1.0 / std::sqrt(1.0 + t * t);
            const double s = t * c;

            const double app = a[p][p];
            const double aqq = a[q][q];
            a[p][p] = app - t * apq;
            a[q][q] = aqq + t * apq;
            a[p][q] = a[q][p] = 0.0;

            const int r = 3 - p - q;
            const double arp = a[r][p];
            const double arq = a[r][q];
            a[r][p] = a[p][r] = c * arp - s * arq;
            a[r][q] = a[q][r] = s * arp + c * arq;

            for (int i = 0; i < 3; ++i) {
                const double vip = outEigenvectors[i][p];
                const double viq = outEigenvectors[i][q];
                outEigenvectors[i][p] = c * vip - s * viq;
                outEigenvectors[i][q] = s * vip + c * viq;
            }
        }

        outEigenvalues = { a[0][0], a[1][1], a[2][2] };

        // Sort eigenvalues ascending along with eigenvector columns.
        for (int i = 0; i < 2; ++i) {
            int minIdx = i;
            for (int j = i + 1; j < 3; ++j) {
                if (outEigenvalues[j] < outEigenvalues[minIdx]) {
                    minIdx = j;
                }
            }
            if (minIdx != i) {
                std::swap(outEigenvalues[i], outEigenvalues[minIdx]);
                for (int row = 0; row < 3; ++row) {
                    std::swap(outEigenvectors[row][i], outEigenvectors[row][minIdx]);
                }
            }
        }
    }
}
