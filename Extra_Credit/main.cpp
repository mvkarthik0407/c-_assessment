#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "Extra Credit - Best-Fit Ellipse\n"
              << "  Left click : Toggle grid point (gray/blue)\n"
              << "  G          : Generate best-fit ellipse (requires >= 5 points)\n"
              << "  C          : Clear grid and ellipse\n"
              << "  ESC        : Exit\n" << std::endl;

    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(500, 500, "Extra Credit - Best-Fit Ellipse");
    glutMainLoop();
    return 0;
}
