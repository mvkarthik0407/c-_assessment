#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "Problem 2 - Best-Fit Circle\n"
              << "  Left click : Toggle grid point (gray/blue)\n"
              << "  G          : Generate best-fit circle\n"
              << "  C          : Clear grid and circle\n"
              << "  ESC        : Exit\n" << std::endl;

    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(500, 500, "Problem 2 - Best-Fit Circle");
    glutMainLoop();
    return 0;
}
