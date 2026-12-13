#ifndef GridModel_h
#define GridModel_h

#include "GeometryUtils.h"
#include <vector>

//! Represents the logical 20x20 grid of selectable points, independent of pixel coordinates.
class GridModel
{
public:
    static constexpr int DefaultRows = 20;
    static constexpr int DefaultCols = 20;

    struct PointState
    {
        int row;
        int col;
        bool selected;
    };

    //! Construct a grid with the specified dimensions (defaults to 20x20).
    explicit GridModel(int rows = DefaultRows, int cols = DefaultCols);

    int rows() const { return _rows; }
    int cols() const { return _cols; }
    int totalPoints() const { return static_cast<int>(_points.size()); }

    //! Access point state by linear index [0, totalPoints() - 1].
    const PointState& pointAt(int index) const;
    //! Access point state by logical (row, col).
    const PointState& pointAt(int row, int col) const;

    //! Set selection state for a point at linear index.
    void setSelected(int index, bool selected);
    //! Set selection state for a point at (row, col).
    void setSelected(int row, int col, bool selected);
    //! Toggle selection state for a point at linear index.
    //! \return New selection state after toggling.
    bool toggleSelected(int index);
    //! Reset all grid points to unselected.
    void clearSelection();

    //! Return the count of currently selected points.
    int selectedCount() const;

    //! Collect logical coordinates (x = col, y = row) of all currently selected points.
    std::vector<Point2D> getSelectedLogicalPoints() const;

    //! Convert (row, col) to linear index.
    int toIndex(int row, int col) const;

private:
    int _rows;
    int _cols;
    std::vector<PointState> _points;
};

#endif // GridModel_h
