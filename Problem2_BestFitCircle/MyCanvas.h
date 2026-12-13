#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CircleFitter.h"
#include "CoordinateMapper.h"
#include "GridModel.h"

//! Interactive canvas for Problem 2: Best-Fit Circle.
//! Displays a 20x20 grid of toggleable points (gray/blue), fits the least-squares
//! circle on 'G', and resets the grid on 'C'.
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
    void renderGrid();
    void renderFittedCircle();

    GridModel _grid;
    CoordinateMapper _mapper;
    CircleFitter _fitter;
    CircleFitResult _fitResult;
};

#endif // MyCanvas_h
