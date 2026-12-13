#include "Canvas.h"
#include <cmath>

std::unique_ptr<Canvas> Canvas::_instance;

Canvas::Canvas()
: _width(0)
, _height(0)
{
}

Canvas::~Canvas()
{
}

void Canvas::clear()
{
    glClear(GL_COLOR_BUFFER_BIT);
}

void Canvas::swapBuffers()
{
    glutSwapBuffers();
}

void Canvas::setLineWidth(GLfloat width)
{
    glLineWidth(width);
}

void Canvas::resetLineWidth()
{
    glLineWidth(DefaultLineWidth);
}

void Canvas::drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue)
{
    drawPointF(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy), red, green, blue);
}

void Canvas::drawPointF(GLfloat cx, GLfloat cy, GLubyte red, GLubyte green, GLubyte blue)
{
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_POINTS);
    glVertex2f(cx + 0.5f, glY + 0.5f);
    glEnd();
}

void Canvas::drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue)
{
    drawCircleF(static_cast<GLfloat>(cx), static_cast<GLfloat>(cy), static_cast<GLfloat>(radius), red, green, blue);
}

void Canvas::drawCircleF(GLfloat cx, GLfloat cy, GLfloat radius, GLubyte red, GLubyte green, GLubyte blue)
{
    if (radius <= 0.0f) {
        return;
    }
    static const int numSlices = 72;
    static const GLfloat deltaAngle = 2.0f * std::atan2(0.0f, -1.0f) / numSlices;
    const GLfloat glY = static_cast<GLfloat>(_height) - cy;
    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat angle = 0.0f;
    for (int i = 0; i < numSlices; ++i, angle += deltaAngle) {
        glVertex2f(cx + 0.5f + radius * std::cos(angle), glY + 0.5f + radius * std::sin(angle));
    }
    glEnd();
}

void Canvas::drawEllipseF(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor, GLfloat angleRad,
                          GLubyte red, GLubyte green, GLubyte blue)
{
    if (semiMajor <= 0.0f || semiMinor <= 0.0f) {
        return;
    }
    static const int numSlices = 120;
    static const GLfloat deltaAngle = 2.0f * std::atan2(0.0f, -1.0f) / numSlices;
    const GLfloat cosTheta = std::cos(angleRad);
    const GLfloat sinTheta = std::sin(angleRad);

    glColor3ub(red, green, blue);
    glBegin(GL_LINE_LOOP);
    GLfloat t = 0.0f;
    for (int i = 0; i < numSlices; ++i, t += deltaAngle) {
        const GLfloat localX = semiMajor * std::cos(t);
        const GLfloat localY = semiMinor * std::sin(t);
        // Rotate in canvas coordinates (+X right, +Y down), then flip Y for OpenGL (+Y up).
        const GLfloat canvasX = cx + localX * cosTheta - localY * sinTheta;
        const GLfloat canvasY = cy + localX * sinTheta + localY * cosTheta;
        const GLfloat glY = static_cast<GLfloat>(_height) - canvasY;
        glVertex2f(canvasX + 0.5f, glY + 0.5f);
    }
    glEnd();
}

void Canvas::setWindowTitle(const std::string& title)
{
    glutSetWindowTitle(title.c_str());
}

void Canvas::refresh()
{
    glutPostRedisplay();
}

void Canvas::reshape(GLuint width, GLuint height)
{
    _width = width;
    _height = height;
    glViewport(0, 0, _width, _height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, _width, 0, _height);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

Canvas& Canvas::GetInstance()
{
    return *_instance.get();
}

void Canvas::SetInstance(Canvas* instance)
{
    _instance.reset(instance);
}

void DisplayFunc()
{
    Canvas::GetInstance().display();
}

void ReshapeFunc(int width, int height)
{
    Canvas::GetInstance().reshape(width, height);
}

void MouseFunc(int button, int state, int x, int y)
{
    Canvas::GetInstance().onMouseButton(button, state, x, y);
}

void MotionFunc(int x, int y)
{
    Canvas::GetInstance().onMouseMotion(x, y);
}

void KeyboardFunc(unsigned char key, int x, int y)
{
    Canvas::GetInstance().onKeyboard(key, x, y);
}

void Canvas::create(GLuint width, GLuint height, const std::string& title)
{
    static const GLfloat backColor[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    _width = width;
    _height = height;
    glutInitWindowSize(_width, _height);
    glutInitDisplayMode(GLUT_RGBA | GLUT_DOUBLE);
    glutCreateWindow(title.c_str());
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glClearColor(backColor[0], backColor[1], backColor[2], backColor[3]);
    glEnable(GL_POINT_SMOOTH);
    glPointSize(DefaultPointSize);
    glEnable(GL_LINE_SMOOTH);
    glLineWidth(DefaultLineWidth);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glutDisplayFunc(DisplayFunc);
    glutReshapeFunc(ReshapeFunc);
    glutKeyboardFunc(KeyboardFunc);
    glutMouseFunc(MouseFunc);
    glutMotionFunc(MotionFunc);
    Canvas::SetInstance(this);
}
