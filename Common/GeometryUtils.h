#ifndef GeometryUtils_h
#define GeometryUtils_h

#include <array>

//! Simple 2D point in continuous floating-point space.
struct Point2D
{
    double x;
    double y;

    Point2D() : x(0.0), y(0.0) {}
    Point2D(double xVal, double yVal) : x(xVal), y(yVal) {}
};

//! Geometric representation of a 2D circle.
struct Circle2D
{
    double cx;
    double cy;
    double radius;
    bool valid;

    Circle2D() : cx(0.0), cy(0.0), radius(0.0), valid(false) {}
    Circle2D(double centerX, double centerY, double r, bool isValid = true)
        : cx(centerX), cy(centerY), radius(r), valid(isValid) {}
};

//! Geometric representation of a rotated 2D ellipse.
struct Ellipse2D
{
    double cx;
    double cy;
    double semiMajor;
    double semiMinor;
    double angleRad;
    bool valid;

    Ellipse2D()
        : cx(0.0), cy(0.0), semiMajor(0.0), semiMinor(0.0), angleRad(0.0), valid(false) {}
    Ellipse2D(double centerX, double centerY, double a, double b, double theta, bool isValid = true)
        : cx(centerX), cy(centerY), semiMajor(a), semiMinor(b), angleRad(theta), valid(isValid) {}
};

namespace GeometryUtils
{
    using Matrix3x3 = std::array<std::array<double, 3>, 3>;
    using Vector3 = std::array<double, 3>;

    //! Compute squared Euclidean distance between two points.
    double distanceSquared(const Point2D& a, const Point2D& b);

    //! Compute Euclidean distance between two points.
    double distance(const Point2D& a, const Point2D& b);

    //! Solve a 3x3 linear system A * x = b using Gaussian elimination with partial pivoting.
    //! \return true if the system is non-singular and solved cleanly; false if singular/unstable.
    bool solveLinearSystem3x3(Matrix3x3 a, Vector3 b, Vector3& outX, double pivotTolerance = 1e-10);

    //! Invert a 3x3 matrix using Gauss-Jordan elimination with partial pivoting.
    //! \return true if the matrix is invertible within pivotTolerance; false otherwise.
    bool invertMatrix3x3(Matrix3x3 a, Matrix3x3& outInv, double pivotTolerance = 1e-10);

    //! Compute all eigenvalues and orthonormal eigenvectors of a 3x3 real symmetric matrix
    //! using cyclic Jacobi rotations.
    //! Columns of outEigenvectors correspond to outEigenvalues (sorted ascending).
    void jacobiEigen3x3(Matrix3x3 a, Vector3& outEigenvalues, Matrix3x3& outEigenvectors);
}

#endif // GeometryUtils_h
