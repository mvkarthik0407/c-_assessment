#ifndef CircleFitter_h
#define CircleFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

enum class CircleFitStatus
{
    Success,
    InsufficientPoints,
    DegenerateOrCollinear,
    UnstableFit
};

struct CircleFitResult
{
    Circle2D circle;
    CircleFitStatus status;
    std::string message;
    double rmsError;

    CircleFitResult()
        : status(CircleFitStatus::InsufficientPoints)
        , rmsError(0.0)
    {
    }
};

//! Computes the algebraic least-squares best-fit circle for a set of 2D points.
class CircleFitter
{
public:
    //! Fit a circle (x - cx)^2 + (y - cy)^2 = r^2 to the supplied 2D points.
    //! \param points   Input points (in logical grid or continuous 2D coordinates).
    //! \return CircleFitResult containing status, fitted circle, RMS error, and diagnostic message.
    CircleFitResult fit(const std::vector<Point2D>& points) const;
};

#endif // CircleFitter_h
