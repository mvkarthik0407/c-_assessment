#include "MyCanvas.h"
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

    constexpr GLubyte FittedCircleRed = 215;
    constexpr GLubyte FittedCircleGreen = 30;
    constexpr GLubyte FittedCircleBlue = 30;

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

void MyCanvas::renderFittedCircle()
{
    if (!_fitResult.circle.valid) {
        return;
    }

    const Point2D centerCanvas = _mapper.gridToCanvas(_fitResult.circle.cx, _fitResult.circle.cy);
    const GLfloat radiusCanvas = static_cast<GLfloat>(
        _mapper.gridRadiusToCanvas(_fitResult.circle.radius));

    if (radiusCanvas > 0.0f) {
        setLineWidth(FittedLineWidth);
        drawCircleF(static_cast<GLfloat>(centerCanvas.x), static_cast<GLfloat>(centerCanvas.y),
                    radiusCanvas, FittedCircleRed, FittedCircleGreen, FittedCircleBlue);
        resetLineWidth();
    }
}

void MyCanvas::display()
{
    clear();
    renderGrid();
    renderFittedCircle();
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
        if (_fitResult.status == CircleFitStatus::Success) {
            std::cout << std::fixed << std::setprecision(3)
                      << "Best-fit circle: center=(" << _fitResult.circle.cx
                      << ", " << _fitResult.circle.cy << "), r=" << _fitResult.circle.radius
                      << ", rms=" << _fitResult.rmsError << std::endl;
            setWindowTitle("Problem 2 - Best-Fit Circle");
        } else {
            std::cout << "Fit failed: " << _fitResult.message << std::endl;
            setWindowTitle("Problem 2 - Best-Fit Circle (" + _fitResult.message + ")");
        }
        refresh();
        break;
    }
    case 'c':
    case 'C':
        _grid.clearSelection();
        _fitResult = CircleFitResult();
        setWindowTitle("Problem 2 - Best-Fit Circle");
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
