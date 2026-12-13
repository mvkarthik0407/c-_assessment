# Algorithm Explanation

## 1. Shared Foundation (`Common`)

### Logical Grid vs. Canvas Space Separation
- `GridModel` stores the 20 × 20 grid strictly by integer `(row, col)` indices (`0..19`) and boolean `selected` state (`O(400)` storage and iteration).
- `CoordinateMapper` transforms between continuous logical grid coordinates `[0, 19] × [0, 19]` and canvas pixel coordinates `[0, width] × [0, height]` using an isotropic spacing:
  $$\text{spacing} = \frac{\min(\text{usableWidth}, \text{usableHeight})}{19}$$
  Because X and Y share the same spacing, Euclidean circles in pixel space remain true circles in logical grid space, and window resizing automatically scales the grid and fitted/rasterized geometry cleanly.
- `Canvas` was extended to register `glutMotionFunc()` forwarding to `virtual void onMouseMotion(int x, int y)` so Problem 1 can track continuous left-button dragging, plus `setLineWidth()`, `resetLineWidth()`, `drawCircleF()`, and `drawEllipseF()`.

---

## 2. Problem 1 – Circle Rasterization (`CircleRasterizer`)

### Coordinate Handling
On `GLUT_LEFT_BUTTON` press, pixel `(x, y)` is converted via `CoordinateMapper::canvasToGrid` into continuous floating-point grid coordinates `(cx, cy)` **without snapping** to integer lattice points. While dragging (`onMouseMotion`), the radius is updated continuously as:
$$r = \sqrt{(x_{\text{cur}} - c_x)^2 + (y_{\text{cur}} - c_y)^2}$$

### Nearest-Neighbor Selection Criterion
For every grid point $P_i = (\text{col}_i, \text{row}_i)$ in `GridModel` (`O(400)`), we compute:
$$d_i = \sqrt{(\text{col}_i - c_x)^2 + (\text{row}_i - c_y)^2}, \qquad e_i = |d_i - r|$$

A grid point is selected if $e_i \le 0.5$ grid units.

**Mathematical justification (gap-free guarantee):**  
Consider any intersection $(x, y)$ of the continuous circle with a horizontal grid line $y = \text{row}$ (or vertical line $x = \text{col}$). The nearest lattice point along that grid line has distance at most $0.5$ grid units from $(x, y)$. By the triangle inequality:
$$|d(\text{lattice}, C) - r| = |d(\text{lattice}, C) - d((x, y), C)| \le d(\text{lattice}, (x, y)) \le 0.5$$
Therefore, selecting all points with $|d_i - r| \le 0.5$ is rotationally symmetric, has no directional bias, produces a thin ring, and is guaranteed not to leave connectivity gaps for any circle with $r \ge 0.5$.

For tiny circles ($0 < r < 0.707$) wholly inside a single grid cell where no point satisfies $|d_i - r| \le 0.5$, a fallback selects the grid point(s) minimizing $|d_i - r|$ provided the minimum error is within $0.75$ grid units (half a cell diagonal). Circles with $r \le 10^{-6}$ or completely outside the grid safely produce an empty selection.

### Inner and Outer Bounding Circles
Over the set of selected grid points $S$, the inner and outer bounding circles share the original unsnapped center $(c_x, c_y)$ with radii:
$$r_{\text{inner}} = \min_{i \in S} d_i, \qquad r_{\text{outer}} = \max_{i \in S} d_i$$
Both are drawn in thin red (`1.0f` line width) beneath the thick blue original circle (`3.5f` line width).

---

## 3. Problem 2 – Best-Fit Circle (`CircleFitter`)

### Formulation
Starting from the circle equation $(x - c_x)^2 + (y - c_y)^2 = r^2$, we first translate the $n$ selected points $(x_i, y_i)$ to their centroid $(\bar{x}, \bar{y})$:
$$u_i = x_i - \bar{x}, \qquad v_i = y_i - \bar{y}, \qquad z_i = u_i^2 + v_i^2$$
Centering improves numerical conditioning by removing large constant offsets. In centered coordinates, the algebraic circle model is:
$$u^2 + v^2 + A u + B v + C = 0$$
Minimizing $\sum_{i=1}^n (u_i^2 + v_i^2 + A u_i + B v_i + C)^2$ yields the 3 × 3 normal equations:
$$\begin{bmatrix}
\sum u_i^2 & \sum u_i v_i & \sum u_i \\
\sum u_i v_i & \sum v_i^2 & \sum v_i \\
\sum u_i & \sum v_i & n
\end{bmatrix}
\begin{bmatrix} A \\ B \\ C \end{bmatrix}
=
-\begin{bmatrix}
\sum u_i z_i \\
\sum v_i z_i \\
\sum z_i
\end{bmatrix}$$

We solve this system via Gaussian elimination with scaled partial pivoting (`GeometryUtils::solveLinearSystem3x3`) in $O(n)$ moment accumulation + $O(1)$ solve time, and recover:
$$c_x = \bar{x} - \frac{A}{2}, \qquad c_y = \bar{y} - \frac{B}{2}, \qquad r = \sqrt{\frac{A^2 + B^2}{4} - C}$$

### Degeneracy & Validation Checks
- **0, 1, or 2 points**: Rejected (`InsufficientPoints`).
- **Repeated / zero-spread points**: Rejected when $\text{trace} = \sum u_i^2 + \sum v_i^2 \le 10^{-10}$.
- **Collinear / nearly collinear points**: Checked via the scale-invariant normalized 2 × 2 covariance determinant $\det_2 = S_{uu} S_{vv} - S_{uv}^2 \le 10^{-9} \cdot \text{trace}^2$, pivot singularity checks during Gaussian elimination, and bounded radius check ($r \le 500 \cdot \text{rmsSpread}$).
- **Non-positive $r^2$ or non-finite values**: Rejected safely without drawing.

---

## 4. Extra Credit – Best-Fit Ellipse (`EllipseFitter`)

### Halíř & Flusser (1998) Direct Least-Squares Ellipse Fit
A general conic is $a x^2 + b x y + c y^2 + d x + e y + f = 0$. It represents a real ellipse when $4ac - b^2 > 0$.

1. **Normalization**: Points are shifted to centroid $(\bar{x}, \bar{y})$ and scaled by RMS spread $s = \sqrt{\frac{1}{n}\sum (u_i^2 + v_i^2)}$ so quadratic and linear terms share comparable magnitude.
2. **Block Scatter Decomposition**: Split the design matrix into $D_1 = [x_n^2, x_n y_n, y_n^2]$ and $D_2 = [x_n, y_n, 1]$, forming $S_1 = D_1^T D_1$, $S_2 = D_1^T D_2$, and $S_3 = D_2^T D_2$. $S_3$ is singular only if all points are collinear, which is checked explicitly before inverting $S_3$ via Gauss-Jordan elimination.
3. **Reduced 3 × 3 Eigenproblem**: Eliminating the linear coefficients $\mathbf{a}_2 = -S_3^{-1} S_2^T \mathbf{a}_1$ produces the 3 × 3 symmetric positive semi-definite matrix $M = S_1 - S_2 S_3^{-1} S_2^T$. We diagonalize $M$ with cyclic Jacobi rotations (`GeometryUtils::jacobiEigen3x3`). If $M$ has a zero eigenvalue whose eigenvector satisfies $4ac - b^2 > 0$, it yields the exact noiseless ellipse directly; otherwise we reduce $M \mathbf{a}_1 = \lambda C_1 \mathbf{a}_1$ to the symmetric 3 × 3 eigenproblem $B = M^{1/2} C_1^{-1} M^{1/2}$, diagonalize $B$ with Jacobi rotations, and select the eigenvector satisfying $4ac - b^2 > 0$ that minimizes the algebraic error.
4. **Geometric Parameter Extraction**: Evaluating the conic in centered coordinates $(u, v)$ avoids catastrophic cancellation:
   $$u_c = \frac{b e_v - 2 c d_u}{4ac - b^2}, \qquad v_c = \frac{b d_u - 2 a e_v}{4ac - b^2}, \qquad \text{rhs} = -\left(f_{uv} + \frac{d_u u_c + e_v v_c}{2}\right)$$
   The semi-axes come from the eigenvalues $\lambda_{\min}, \lambda_{\max}$ of $\begin{bmatrix} a & b/2 \\ b/2 & c \end{bmatrix}$:
   $$a_{\text{semi}} = \sqrt{\frac{\text{rhs}}{\lambda_{\min}}}, \qquad b_{\text{semi}} = \sqrt{\frac{\text{rhs}}{\lambda_{\max}}}, \qquad \theta = \frac{1}{2} \operatorname{atan2}(-b, c - a)$$
5. **Rendering**: `Canvas::drawEllipseF` samples 120 points along the rotated ellipse using `GL_LINE_LOOP`.
