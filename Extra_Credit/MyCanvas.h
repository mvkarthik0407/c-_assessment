#ifndef MyCanvas_h
#define MyCanvas_h

#include "Canvas.h"
#include "CoordinateMapper.h"
#include "EllipseFitter.h"
#include "GridModel.h"

//! Interactive canvas for Extra Credit: Best-Fit Ellipse.
//! Extends Problem 2 so pressing 'G' computes and displays the best-fit rotated ellipse,
//! and pressing 'C' clears the grid and fitted ellipse.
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
    void renderFittedEllipse();

    GridModel _grid;
    CoordinateMapper _mapper;
    EllipseFitter _fitter;
    EllipseFitResult _fitResult;
};

#endif // MyCanvas_h
