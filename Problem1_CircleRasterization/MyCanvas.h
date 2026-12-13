#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CircleRasterizer.h"
#include "CoordinateMapper.h"
#include "GridModel.h"

//! Interactive canvas for Problem 1: Circle Rasterization.
//! Displays a 20x20 grid, lets the user click-and-drag to define a circle,
//! highlights the nearest representative grid points in blue, and draws the
//! original (thick blue) and inner/outer bounding (thin red) circles.
class MyCanvas : public Canvas
{
public:
    MyCanvas();
    ~MyCanvas() override;

    void reshape(GLuint width, GLuint height) override;
    void display() override;
    void onKeyboard(unsigned char key, int x, int y) override;
    void onMouseButton(int button, int state, int x, int y) override;
    void onMouseMotion(int x, int y) override;

private:
    void resetState();
    void renderGrid();
    void renderCircles();

    GridModel _grid;
    CoordinateMapper _mapper;
    CircleRasterizer _rasterizer;

    bool _isDragging;
    bool _hasFinalResult;
    Circle2D _activeCircleGrid;
    RasterizationResult _rasterResult;
};

#endif // MyCanvas_h
