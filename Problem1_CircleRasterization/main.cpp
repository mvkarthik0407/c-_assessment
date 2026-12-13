#include "MyCanvas.h"
#include <iostream>

int main(int argc, char** argv)
{
    std::cout << "Problem 1 - Circle Rasterization\n"
              << "  Left click & drag : Draw circle center and radius\n"
              << "  C                 : Clear grid\n"
              << "  ESC               : Exit\n" << std::endl;

    glutInit(&argc, argv);
    MyCanvas* canvas = new MyCanvas();
    canvas->create(500, 500, "Problem 1 - Circle Rasterization");
    glutMainLoop();
    return 0;
}
