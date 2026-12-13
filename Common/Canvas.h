#ifndef Canvas_h
#define Canvas_h

#include <string>
#include <memory>
#include "glut.h"

//! Canvas represents a 2D window with built-in support for drawing points, circles, and ellipses,
//! as well as receiving and processing window refresh, window resize, mouse input, mouse motion,
//! and keyboard input events.
//! The canvas coordinate system origin is located in the upper left hand corner with the X axis
//! pointing right and the Y axis pointing down.
class Canvas
{
public:
    //! Default destructor.
    virtual ~Canvas();
    //! Create a canvas of a specific initial size displaying the given text string in the title bar.
    //! \param width    Initial canvas width in pixels.
    //! \param height   Initial canvas height in pixels.
    //! \param title    Canvas title string.
    void create(GLuint width, GLuint height, const std::string& title);
    //! Receive window resize events.
    //! \param width    New window width in pixels.
    //! \param height   New window height in pixels.
    virtual void reshape(GLuint width, GLuint height);
    //! Receive a window refresh event and redraw the entire canvas.
    virtual void display() = 0;
    //! Receive and process keyboard input events.
    //! \param key      Keyboard character.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onKeyboard(unsigned char key, int x, int y) = 0;
    //! Receive and process mouse button events.
    //! \param button   Which mouse button the event is generated for,
    //!                 one of GLUT_LEFT_BUTTON, GLUT_MIDDLE_BUTTON, or GLUT_RIGHT_BUTTON.
    //! \param state    Mouse button state, one of GLUT_UP or GLUT_DOWN.
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseButton(int button, int state, int x, int y) = 0;
    //! Receive and process mouse drag motion events (while a mouse button is held).
    //! \param x        Mouse X coordinate in pixels.
    //! \param y        Mouse Y coordinate in pixels.
    virtual void onMouseMotion(int x, int y) = 0;
    //! Access the singleton canvas instance.
    static Canvas& GetInstance();
protected:
    //! Default line width configured during canvas creation.
    static constexpr GLfloat DefaultLineWidth = 1.3f;
    //! Default point size configured during canvas creation.
    static constexpr GLfloat DefaultPointSize = 10.0f;

    //! Default constructor, protected for singleton object.
    Canvas();
    //! Disable copy constructor for singleton object.
    Canvas(const Canvas&) = delete;
    //! Disable assignment operator for singleton object.
    Canvas& operator=(const Canvas&) = delete;
    //! Trigger a window refresh event to redraw the canvas.
    void refresh();
    //! Clear the canvas to the background color.
    void clear();
    //! Show the canvas on the screen.
    void swapBuffers();
    //! Set the OpenGL line width for subsequent stroke primitives.
    //! \param width    Stroke width in pixels.
    void setLineWidth(GLfloat width);
    //! Restore the OpenGL line width to DefaultLineWidth.
    void resetLineWidth();
    //! Draw a point on the canvas at the specified location using the given RGB color.
    //! \param cx       Point center X coordinate in pixels.
    //! \param cy       Point center Y coordinate in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawPoint(GLint cx, GLint cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a point on the canvas using floating-point pixel coordinates.
    void drawPointF(GLfloat cx, GLfloat cy, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas at the specified location with the given radius and RGB color.
    //! \param cx       Circle center X coordinate in pixels.
    //! \param cy       Circle center Y coordinate in pixels.
    //! \param radius   Circle radius in pixels.
    //! \param red      Red component of the RGB color (0-255).
    //! \param green    Green component of the RGB color (0-255).
    //! \param blue     Blue component of the RGB color (0-255).
    void drawCircle(GLint cx, GLint cy, GLuint radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a circle on the canvas using floating-point center and radius.
    void drawCircleF(GLfloat cx, GLfloat cy, GLfloat radius, GLubyte red, GLubyte green, GLubyte blue);
    //! Draw a rotated ellipse on the canvas using floating-point center, semi-axes, and angle.
    //! \param cx           Ellipse center X coordinate in pixels.
    //! \param cy           Ellipse center Y coordinate in pixels.
    //! \param semiMajor    Semi-major axis length in pixels.
    //! \param semiMinor    Semi-minor axis length in pixels.
    //! \param angleRad     Rotation angle of major axis in radians (canvas space: +X right, +Y down).
    void drawEllipseF(GLfloat cx, GLfloat cy, GLfloat semiMajor, GLfloat semiMinor, GLfloat angleRad,
                      GLubyte red, GLubyte green, GLubyte blue);
    //! Update the window title bar text.
    void setWindowTitle(const std::string& title);
    //! Set the singleton canvas instance.
    static void SetInstance(Canvas* instance);
protected:
    GLuint _width;
    GLuint _height;
    static std::unique_ptr<Canvas> _instance;
};

#endif // Canvas_h
