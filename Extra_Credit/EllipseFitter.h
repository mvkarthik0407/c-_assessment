#ifndef EllipseFitter_h
#define EllipseFitter_h

#include "GeometryUtils.h"
#include <string>
#include <vector>

enum class EllipseFitStatus
{
    Success,
    InsufficientPoints,
    DegenerateOrCollinear,
    UnstableFit
};

struct EllipseFitResult
{
    Ellipse2D ellipse;
    EllipseFitStatus status;
    std::string message;
    double rmsAlgebraicError;

    EllipseFitResult()
        : status(EllipseFitStatus::InsufficientPoints)
        , rmsAlgebraicError(0.0)
    {
    }
};

//! Fits a general rotated 2D ellipse to a set of points using the numerically stable
//! Halir & Flusser (1998) formulation of Fitzgibbon's direct least-squares conic fit
//! subject to the ellipse constraint 4*a*c - b^2 > 0.
class EllipseFitter
{
public:
    //! Fit an ellipse to the supplied 2D points.
    //! \param points   Input points (requires at least 5 non-collinear points).
    EllipseFitResult fit(const std::vector<Point2D>& points) const;
};

#endif // EllipseFitter_h
