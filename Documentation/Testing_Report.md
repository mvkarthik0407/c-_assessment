# Testing Report

## 1. Build Verification

All Visual Studio projects were built cleanly at `/W4` (`stdcpp14`, `Win32`, `PlatformToolset=v145`) with **0 warnings and 0 errors**:

| Solution | Configuration | Result | Output Binary |
|---|---|---|---|
| `Problem1_CircleRasterization\Problem1_CircleRasterization.sln` | Debug \| Win32 | Passed (0 warnings) | `Problem1_CircleRasterization\Debug\Problem1_CircleRasterization.exe` |
| `Problem1_CircleRasterization\Problem1_CircleRasterization.sln` | Release \| Win32 | Passed (0 warnings) | `Problem1_CircleRasterization\Release\Problem1_CircleRasterization.exe` |
| `Problem2_BestFitCircle\Problem2_BestFitCircle.sln` | Debug \| Win32 | Passed (0 warnings) | `Problem2_BestFitCircle\Debug\Problem2_BestFitCircle.exe` |
| `Problem2_BestFitCircle\Problem2_BestFitCircle.sln` | Release \| Win32 | Passed (0 warnings) | `Problem2_BestFitCircle\Release\Problem2_BestFitCircle.exe` |
| `Extra_Credit\ExtraCredit_BestFitEllipse.sln` | Debug \| Win32 | Passed (0 warnings) | `Extra_Credit\Debug\ExtraCredit_BestFitEllipse.exe` |
| `Extra_Credit\ExtraCredit_BestFitEllipse.sln` | Release \| Win32 | Passed (0 warnings) | `Extra_Credit\Release\ExtraCredit_BestFitEllipse.exe` |
| `Tests\UnitTests.vcxproj` | Release \| Win32 | Passed (0 warnings) | `Tests\Release\UnitTests.exe` |

---

## 2. Automated Unit Test Results (`Tests\Release\UnitTests.exe`)

| Suite | Scenarios Covered | Actual Result | Status |
|---|---|---|---|
| `GridModel` | 20×20 (400 points) initialization, all initially unselected, toggle on/off, `setSelected`, `getSelectedLogicalPoints`, `clearSelection` | All assertions passed | Pass |
| `CoordinateMapper` | Centered 500×500 grid mapping, continuous unsnapped `canvasToGrid`/`gridToCanvas` round-trip, point hit-testing within threshold, rejection of midpoint clicks, isotropic spacing on 800×400 canvas | All assertions passed | Pass |
| `CircleRasterizer` | Non-integer center `(9.37, 10.62), r=5.4` gap-free coverage (`|d - r| <= 0.5`), `r_inner <= r_outer` bounds, boundary circle `(0.2, 0.2), r=3.5`, tiny sub-cell fallback `(5.5, 5.5), r=0.2`, zero-radius and off-grid safe handling | All assertions passed | Pass |
| `CircleFitter` | 0/1/2 points rejected (`InsufficientPoints`), repeated identical points rejected, horizontal/vertical/diagonal collinear points rejected, nearly collinear points rejected, exact recovery of non-integer `(8.75, 11.25), r=4.6` (`<1e-9` error), exact recovery on 20×20 integer Pythagorean points `(10, 10), r=5` | All assertions passed | Pass |
| `EllipseFitter` | `<5` points rejected, collinear and repeated points rejected, horizontal (`0 deg`), vertical (`90 deg`), rotated (`35 deg`), nearly circular, exact circle (`a=b=5`), discrete grid ellipse, and poorly distributed L-shaped points without NaN/Inf | All assertions passed | Pass |

---

## 3. Interactive GUI & Event Verification

All three Release executables were launched and driven with real Win32 mouse/keyboard events, with rendered output captured in `Documentation/Screenshots/`:

| Test | Expected Result | Actual Result | Status |
|---|---|---|---|
| Application startup (`Problem1_CircleRasterization.exe`) | 20 × 20 gray grid appears | 400 evenly spaced gray points rendered (`Screenshots/Initial_Grid.png`) | Pass |
| Circle drag & rasterization (Problem 1) | Drag previews radius; release highlights blue points, thick blue original circle, thin red inner/outer circles | `center=(9.50, 9.50), r=5.02, selected=28, r_inner=4.53, r_outer=5.15` rendered (`Screenshots/Circle_Rasterization.png`) | Pass |
| Problem 1 reset on second drag | Grid resets and rasterizes new circle | Second drag reset prior result and computed `center=(5.20, 5.20), r=3.03, selected=18, r_inner=2.54, r_outer=3.42` | Pass |
| Point selection (`Problem2_BestFitCircle.exe`) | Clicking grid points toggles gray/blue | Selected 10 points cleanly (`Screenshots/Selected_Points.png`) | Pass |
| Best-fit circle (`G` key, Problem 2) | Least-squares circle displayed through selected points | Fitted circle rendered (`Screenshots/Best_Fit_Circle.png`); exact `(10.000, 10.000), r=5.000, rms=0.000` verified | Pass |
| Clear command (`C` key, Problem 2 & Extra Credit) | Grid points return to gray and fitted curve disappears | Console confirmed `Grid cleared.` and selection reset | Pass |
| Invalid GUI inputs (`G` with 0 points / 3 collinear points) | Safe diagnostic message without crash | Reported `No points selected` and `Selected points are collinear or nearly collinear` cleanly | Pass |
| Best-fit ellipse (`ExtraCredit_BestFitEllipse.exe`) | Rotated ellipse displayed for selected points | Rendered tilted ellipse `center=(9.815, 9.572), a=5.994, b=3.390, angle=-17.102 deg, alg_rms=0.033` (`Screenshots/Best_Fit_Ellipse.png`) | Pass |

---

## 4. Captured Screenshots

- [Initial_Grid.png](Screenshots/Initial_Grid.png)
- [Circle_Rasterization.png](Screenshots/Circle_Rasterization.png)
- [Selected_Points.png](Screenshots/Selected_Points.png)
- [Best_Fit_Circle.png](Screenshots/Best_Fit_Circle.png)
- [Best_Fit_Ellipse.png](Screenshots/Best_Fit_Ellipse.png)
