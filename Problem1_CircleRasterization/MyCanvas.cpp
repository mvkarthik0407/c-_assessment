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

    constexpr GLubyte PreviewRed = 80;
    constexpr GLubyte PreviewGreen = 130;
    constexpr GLubyte PreviewBlue = 220;

    constexpr GLubyte OriginalCircleRed = 0;
    constexpr GLubyte OriginalCircleGreen = 70;
    constexpr GLubyte OriginalCircleBlue = 230;

    constexpr GLubyte BoundCircleRed = 215;
    constexpr GLubyte BoundCircleGreen = 30;
    constexpr GLubyte BoundCircleBlue = 30;

    constexpr GLfloat PreviewLineWidth = 1.5f;
    constexpr GLfloat ThickLineWidth = 3.5f;
    constexpr GLfloat ThinLineWidth = 1.0f;
}

MyCanvas::MyCanvas()
    : _grid(GridModel::DefaultRows, GridModel::DefaultCols)
    , _isDragging(false)
    , _hasFinalResult(false)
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

void MyCanvas::resetState()
{
    _grid.clearSelection();
    _hasFinalResult = false;
    _activeCircleGrid = Circle2D();
    _rasterResult = RasterizationResult();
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

void MyCanvas::renderCircles()
{
    if (!_activeCircleGrid.valid) {
        return;
    }

    const Point2D centerCanvas = _mapper.gridToCanvas(_activeCircleGrid.cx, _activeCircleGrid.cy);
    const GLfloat cx = static_cast<GLfloat>(centerCanvas.x);
    const GLfloat cy = static_cast<GLfloat>(centerCanvas.y);
    const GLfloat radiusCanvas = static_cast<GLfloat>(_mapper.gridRadiusToCanvas(_activeCircleGrid.radius));

    if (_isDragging) {
        if (radiusCanvas > 0.0f) {
            setLineWidth(PreviewLineWidth);
            drawCircleF(cx, cy, radiusCanvas, PreviewRed, PreviewGreen, PreviewBlue);
            resetLineWidth();
        }
        return;
    }

    if (_hasFinalResult) {
        if (_rasterResult.hasValidBounds) {
            const GLfloat innerCanvas = static_cast<GLfloat>(
                _mapper.gridRadiusToCanvas(_rasterResult.innerRadius));
            const GLfloat outerCanvas = static_cast<GLfloat>(
                _mapper.gridRadiusToCanvas(_rasterResult.outerRadius));

            setLineWidth(ThinLineWidth);
            if (innerCanvas > 0.0f) {
                drawCircleF(cx, cy, innerCanvas, BoundCircleRed, BoundCircleGreen, BoundCircleBlue);
            }
            if (outerCanvas > 0.0f) {
                drawCircleF(cx, cy, outerCanvas, BoundCircleRed, BoundCircleGreen, BoundCircleBlue);
            }
        }

        if (radiusCanvas > 0.0f) {
            setLineWidth(ThickLineWidth);
            drawCircleF(cx, cy, radiusCanvas,
                        OriginalCircleRed, OriginalCircleGreen, OriginalCircleBlue);
        }
        resetLineWidth();
    }
}

void MyCanvas::display()
{
    clear();
    renderGrid();
    renderCircles();
    swapBuffers();
}

void MyCanvas::onMouseButton(int button, int state, int x, int y)
{
    if (button != GLUT_LEFT_BUTTON) {
        return;
    }

    // Preserve exact continuous coordinates (do not snap center to grid points).
    const Point2D cursorGrid = _mapper.canvasToGrid(static_cast<double>(x), static_cast<double>(y));

    if (state == GLUT_DOWN) {
        resetState();
        _isDragging = true;
        _activeCircleGrid = Circle2D(cursorGrid.x, cursorGrid.y, 0.0, true);
        refresh();
    } else if (state == GLUT_UP && _isDragging) {
        _isDragging = false;
        const Point2D centerGrid(_activeCircleGrid.cx, _activeCircleGrid.cy);
        const double radiusGrid = GeometryUtils::distance(centerGrid, cursorGrid);
        _activeCircleGrid.radius = radiusGrid;

        if (radiusGrid > 1e-6) {
            _rasterResult = _rasterizer.rasterize(_activeCircleGrid, _grid);
            for (int index : _rasterResult.selectedIndices) {
                _grid.setSelected(index, true);
            }
            _hasFinalResult = true;

            std::cout << std::fixed << std::setprecision(2)
                      << "Rasterized circle center=(" << _activeCircleGrid.cx
                      << ", " << _activeCircleGrid.cy << "), r=" << _activeCircleGrid.radius
                      << " | selected=" << _rasterResult.selectedIndices.size()
                      << ", r_inner=" << _rasterResult.innerRadius
                      << ", r_outer=" << _rasterResult.outerRadius << std::endl;
        } else {
            resetState();
            std::cout << "Zero-radius drag ignored; grid reset." << std::endl;
        }
        refresh();
    }
}

void MyCanvas::onMouseMotion(int x, int y)
{
    if (!_isDragging) {
        return;
    }

    const Point2D cursorGrid = _mapper.canvasToGrid(static_cast<double>(x), static_cast<double>(y));
    const Point2D centerGrid(_activeCircleGrid.cx, _activeCircleGrid.cy);
    _activeCircleGrid.radius = GeometryUtils::distance(centerGrid, cursorGrid);
    refresh();
}

void MyCanvas::onKeyboard(unsigned char key, int x, int y)
{
    (void)x;
    (void)y;
    switch (key) {
    case 'c':
    case 'C':
        _isDragging = false;
        resetState();
        refresh();
        break;
    case 27: // ESC
        std::exit(0);
        break;
    default:
        break;
    }
}
