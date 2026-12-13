#include "GridModel.h"
#include <stdexcept>

GridModel::GridModel(int rows, int cols)
    : _rows(rows)
    , _cols(cols)
{
    if (rows <= 0 || cols <= 0) {
        throw std::invalid_argument("Grid dimensions must be positive.");
    }
    _points.reserve(static_cast<size_t>(rows) * static_cast<size_t>(cols));
    for (int r = 0; r < _rows; ++r) {
        for (int c = 0; c < _cols; ++c) {
            _points.push_back(PointState{ r, c, false });
        }
    }
}

int GridModel::toIndex(int row, int col) const
{
    if (row < 0 || row >= _rows || col < 0 || col >= _cols) {
        throw std::out_of_range("Grid row or col out of range.");
    }
    return row * _cols + col;
}

const GridModel::PointState& GridModel::pointAt(int index) const
{
    return _points.at(static_cast<size_t>(index));
}

const GridModel::PointState& GridModel::pointAt(int row, int col) const
{
    return _points.at(static_cast<size_t>(toIndex(row, col)));
}

void GridModel::setSelected(int index, bool selected)
{
    _points.at(static_cast<size_t>(index)).selected = selected;
}

void GridModel::setSelected(int row, int col, bool selected)
{
    _points.at(static_cast<size_t>(toIndex(row, col))).selected = selected;
}

bool GridModel::toggleSelected(int index)
{
    PointState& pt = _points.at(static_cast<size_t>(index));
    pt.selected = !pt.selected;
    return pt.selected;
}

void GridModel::clearSelection()
{
    for (PointState& pt : _points) {
        pt.selected = false;
    }
}

int GridModel::selectedCount() const
{
    int count = 0;
    for (const PointState& pt : _points) {
        if (pt.selected) {
            ++count;
        }
    }
    return count;
}

std::vector<Point2D> GridModel::getSelectedLogicalPoints() const
{
    std::vector<Point2D> result;
    for (const PointState& pt : _points) {
        if (pt.selected) {
            result.emplace_back(static_cast<double>(pt.col), static_cast<double>(pt.row));
        }
    }
    return result;
}
