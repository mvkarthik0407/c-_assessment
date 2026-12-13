#include "MyCanvas.h"
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>

namespace
{
    constexpr GLubyte UnselectedRed = 127;
    constexpr GLubyte UnselectedGreen = 127;
    constexpr GLubyte UnselectedBlue = 127;

    constexpr GLubyte SelectedRed = 0;
    constexpr GLubyte SelectedGreen = 90;
    constexpr GLubyte SelectedBlue = 255;

    constexpr GLubyte FittedEllipseRed = 215;
    constexpr GLubyte FittedEllipseGreen = 30;
    constexpr GLubyte FittedEllipseBlue = 30;

    constexpr GLfloat FittedLineWidth = 2.5f;
}

MyCanvas::MyCanvas()
    : _grid(GridModel::DefaultRows, GridModel::DefaultCols)
{
}

MyCanvas::~MyCanvas()
{
}

void MyCanvas::reshape(GLuint width, GLuint height)
{
    Canvas::reshape(width, height);
    _mapper.configure(static_cast<int>(width), static_cast<int>(height),
                      _grid.rows(), _grid.cols());
}

void MyCanvas::renderGrid()
{
    const int total = _grid.totalPoints();
    for (int i = 0; i < total; ++i) {
        const GridModel::PointState& pt = _grid.pointAt(i);
        const Point2D canvasPos = _mapper.gridToCanvas(static_cast<double>(pt.col),
                                                       static_cast<double>(pt.row));
        if (pt.selected) {
            drawPointF(static_cast<GLfloat>(canvasPos.x), static_cast<GLfloat>(canvasPos.y),
                       SelectedRed, SelectedGreen, SelectedBlue);
        } else {
            drawPointF(static_cast<GLfloat>(canvasPos.x), static_cast<GLfloat>(canvasPos.y),
                       UnselectedRed, UnselectedGreen, UnselectedBlue);
        }
    }
}

void MyCanvas::renderFittedEllipse()
{
    if (!_fitResult.ellipse.valid) {
        return;
    }

    const Point2D centerCanvas = _mapper.gridToCanvas(_fitResult.ellipse.cx, _fitResult.ellipse.cy);
    const GLfloat semiMajorCanvas = static_cast<GLfloat>(
        _mapper.gridRadiusToCanvas(_fitResult.ellipse.semiMajor));
    const GLfloat semiMinorCanvas = static_cast<GLfloat>(
        _mapper.gridRadiusToCanvas(_fitResult.ellipse.semiMinor));

    if (semiMajorCanvas > 0.0f && semiMinorCanvas > 0.0f) {
        setLineWidth(FittedLineWidth);
        drawEllipseF(static_cast<GLfloat>(centerCanvas.x), static_cast<GLfloat>(centerCanvas.y),
                     semiMajorCanvas, semiMinorCanvas,
                     static_cast<GLfloat>(_fitResult.ellipse.angleRad),
                     FittedEllipseRed, FittedEllipseGreen, FittedEllipseBlue);
        resetLineWidth();
    }
}

void MyCanvas::display()
{
    clear();
    renderGrid();
    renderFittedEllipse();
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON || state != GLUT_DOWN) {
        return;
    }

    const int nearestIndex = _mapper.findNearestGridPoint(
        static_cast<double>(x), static_cast<double>(y), _grid);
    if (nearestIndex >= 0) {
        _grid.toggleSelected(nearestIndex);
        refresh();
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    (void)x;
    (void)y;
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    switch (key) {
    case 'g':
    case 'G': {
        const std::vector<Point2D> selected = _grid.getSelectedLogicalPoints();
        _fitResult = _fitter.fit(selected);
        if (_fitResult.status == EllipseFitStatus::Success) {
            const double angleDeg = _fitResult.ellipse.angleRad * 180.0 / std::atan2(0.0, -1.0);
            std::cout << std::fixed << std::setprecision(3)
                      << "Best-fit ellipse: center=(" << _fitResult.ellipse.cx
                      << ", " << _fitResult.ellipse.cy
                      << "), a=" << _fitResult.ellipse.semiMajor
                      << ", b=" << _fitResult.ellipse.semiMinor
                      << ", angle=" << angleDeg << " deg"
                      << ", alg_rms=" << _fitResult.rmsAlgebraicError << std::endl;
            setWindowTitle("Extra Credit - Best-Fit Ellipse");
        } else {
            std::cout << "Fit failed: " << _fitResult.message << std::endl;
            setWindowTitle("Extra Credit - Best-Fit Ellipse (" + _fitResult.message + ")");
        }
        refresh();
        break;
    }
    case 'c':
    case 'C':
        _grid.clearSelection();
        _fitResult = EllipseFitResult();
        setWindowTitle("Extra Credit - Best-Fit Ellipse");
        std::cout << "Grid cleared." << std::endl;
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
