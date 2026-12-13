# Articulus Software Engineer (C++) Assignment

**Candidate:** Venkata Karthik Muppidi

Solutions for **Problem 1 (Circle Rasterization)**, **Problem 2 (Best-Fit Circle)**, and **Extra Credit (Best-Fit Ellipse)** built on the supplied OpenGL/GLUT `Canvas` framework in original C++14 without third-party dependencies.

## Directory Structure

```text
Software_c++_assignment/
├── README.md
├── Common/
│   ├── Canvas.h / Canvas.cpp              # Extended GLUT Canvas (adds mouse motion, line width, ellipse helper)
│   ├── GridModel.h / GridModel.cpp        # Logical 20x20 grid state (400 points, selection flags)
│   ├── CoordinateMapper.h / .cpp          # Isotropic mapping between continuous grid space and canvas pixels
│   ├── GeometryUtils.h / .cpp             # Point2D, Circle2D, Ellipse2D, 3x3 Gaussian elimination, 3x3 Jacobi eigen
│   └── glut.h, glut32.lib, glut32.dll     # Win32 GLUT dependency from starter package
├── Problem1_CircleRasterization/
│   ├── Problem1_CircleRasterization.sln
│   ├── Problem1_CircleRasterization.vcxproj
│   ├── CircleRasterizer.h / .cpp          # Problem 1 nearest-neighbor circle rasterization & bounds
│   ├── MyCanvas.h / MyCanvas.cpp          # Interactive drag-to-draw circle UI
│   └── main.cpp
├── Problem2_BestFitCircle/
│   ├── Problem2_BestFitCircle.sln
│   ├── Problem2_BestFitCircle.vcxproj
│   ├── CircleFitter.h / .cpp              # Problem 2 least-squares circle fitter (3x3 normal equations)
│   ├── MyCanvas.h / MyCanvas.cpp          # Interactive point-toggling UI
│   └── main.cpp
├── Extra_Credit/
│   ├── ExtraCredit_BestFitEllipse.sln
│   ├── ExtraCredit_BestFitEllipse.vcxproj
│   ├── EllipseFitter.h / .cpp             # Halir-Flusser constrained direct least-squares ellipse fitter
│   ├── MyCanvas.h / MyCanvas.cpp          # Interactive point-toggling & rotated ellipse UI
│   └── main.cpp
├── Tests/
│   ├── UnitTests.vcxproj
│   └── UnitTests.cpp                      # Automated unit tests for GridModel, Mapper, Rasterizer, CircleFitter, EllipseFitter
└── Documentation/
    ├── Algorithm_Explanation.md
    └── Testing_Report.md
```

## Development Environment & Dependencies

- **Platform**: Windows (Win32 / x86)
- **IDE / Toolset**: Visual Studio (`PlatformToolset = v145`, C++14, Windows 10 SDK) — can be retargeted to earlier Visual Studio toolsets (`v143`, `v142`, `v120`) via *Project → Retarget Solution*.
- **Libraries**: OpenGL (`opengl32.lib`, `glu32.lib`) and Win32 GLUT (`Common/glut.h`, `Common/glut32.lib`, `Common/glut32.dll`). No external third-party libraries are used.

## Build Instructions

### Visual Studio IDE
1. Open any of the three independent solutions:
   - `Problem1_CircleRasterization/Problem1_CircleRasterization.sln`
   - `Problem2_BestFitCircle/Problem2_BestFitCircle.sln`
   - `Extra_Credit/ExtraCredit_BestFitEllipse.sln`
2. Select **Debug | Win32** or **Release | Win32**.
3. Build and run (**F5** or **Ctrl+F5**). A post-build step automatically copies `Common/glut32.dll` into the output folder.

### Command Line (MSBuild)
```powershell
MSBuild.exe .\Problem1_CircleRasterization\Problem1_CircleRasterization.sln /p:Configuration=Release /p:Platform=Win32 /p:PreferredToolArchitecture=x64
MSBuild.exe .\Problem2_BestFitCircle\Problem2_BestFitCircle.sln /p:Configuration=Release /p:Platform=Win32 /p:PreferredToolArchitecture=x64
MSBuild.exe .\Extra_Credit\ExtraCredit_BestFitEllipse.sln /p:Configuration=Release /p:Platform=Win32 /p:PreferredToolArchitecture=x64
```

To build and run the automated C++ unit test suite:
```powershell
MSBuild.exe .\Tests\UnitTests.vcxproj /p:Configuration=Release /p:Platform=Win32 /p:PreferredToolArchitecture=x64
.\Tests\Release\UnitTests.exe
```

## Controls

### Problem 1 – Circle Rasterization
- **Left-click and drag**: Sets the exact (unsnapped) circle center on mouse-down and previews the radius while dragging.
- **Release left mouse button**: Erases the preview, highlights nearest representative grid points in **blue**, draws the original circle in **thick blue**, and draws the inner/outer bounding circles in **thin red**.
- **Click and drag again** (or press **C**): Resets the grid and previous circles.
- **ESC**: Exit.

### Problem 2 – Best-Fit Circle
- **Left-click** on a grid point: Toggles selection between **gray** (unselected) and **blue** (selected).
- **G**: Computes and displays the least-squares best-fit circle (requires at least 3 non-collinear points).
- **C**: Clears all selected points and removes the fitted circle.
- **ESC**: Exit.

### Extra Credit – Best-Fit Ellipse
- **Left-click** on a grid point: Toggles selection between **gray** and **blue**.
- **G**: Computes and displays the constrained least-squares best-fit rotated ellipse (requires at least 5 non-collinear points).
- **C**: Clears all selected points and removes the fitted ellipse.
- **ESC**: Exit.
