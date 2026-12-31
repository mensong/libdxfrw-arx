/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: geometry types                       **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

#ifndef ARX_GE_H
#define ARX_GE_H

#include <cmath>
#include "drw_base.h"

namespace dxfrw {
namespace arx {

class AcGeVector3d;

//! 2D point, mirrors the small subset of AcGePoint2d used by the adapter.
class AcGePoint2d {
public:
    AcGePoint2d() : x(0.0), y(0.0) {}
    AcGePoint2d(double px, double py) : x(px), y(py) {}

    AcGePoint2d operator+(const AcGePoint2d& p) const { return AcGePoint2d(x + p.x, y + p.y); }
    AcGePoint2d operator-(const AcGePoint2d& p) const { return AcGePoint2d(x - p.x, y - p.y); }
    bool operator==(const AcGePoint2d& p) const { return x == p.x && y == p.y; }
    bool operator!=(const AcGePoint2d& p) const { return !(*this == p); }

public:
    double x;
    double y;
};

//! 3D point, mirrors the small subset of AcGePoint3d used by the adapter.
class AcGePoint3d {
public:
    AcGePoint3d() : x(0.0), y(0.0), z(0.0) {}
    AcGePoint3d(double px, double py, double pz) : x(px), y(py), z(pz) {}

    AcGePoint3d operator+(const AcGePoint3d& p) const { return AcGePoint3d(x + p.x, y + p.y, z + p.z); }
    AcGeVector3d operator-(const AcGePoint3d& p) const;
    AcGePoint3d operator+(const class AcGeVector3d& v) const;
    AcGePoint3d operator-(const class AcGeVector3d& v) const;
    bool operator==(const AcGePoint3d& p) const { return x == p.x && y == p.y && z == p.z; }
    bool operator!=(const AcGePoint3d& p) const { return !(*this == p); }

    double distanceTo(const AcGePoint3d& p) const {
        double dx = x - p.x, dy = y - p.y, dz = z - p.z;
        return sqrt(dx * dx + dy * dy + dz * dz);
    }

public:
    double x;
    double y;
    double z;
};

//! 3D vector, mirrors the small subset of AcGeVector3d used by the adapter.
class AcGeVector3d {
public:
    AcGeVector3d() : x(0.0), y(0.0), z(0.0) {}
    AcGeVector3d(double px, double py, double pz) : x(px), y(py), z(pz) {}
    explicit AcGeVector3d(const AcGePoint3d& p) : x(p.x), y(p.y), z(p.z) {}

    AcGeVector3d operator+(const AcGeVector3d& v) const { return AcGeVector3d(x + v.x, y + v.y, z + v.z); }
    AcGeVector3d operator-(const AcGeVector3d& v) const { return AcGeVector3d(x - v.x, y - v.y, z - v.z); }
    AcGeVector3d operator*(double s) const { return AcGeVector3d(x * s, y * s, z * s); }
    bool operator==(const AcGeVector3d& v) const { return x == v.x && y == v.y && z == v.z; }
    bool operator!=(const AcGeVector3d& v) const { return !(*this == v); }

    double length() const { return sqrt(x * x + y * y + z * z); }
    double dotProduct(const AcGeVector3d& v) const { return x * v.x + y * v.y + z * v.z; }
    AcGeVector3d crossProduct(const AcGeVector3d& v) const {
        return AcGeVector3d(y * v.z - z * v.y, z * v.x - x * v.z, x * v.y - y * v.x);
    }
    AcGeVector3d& normalize() {
        double len = length();
        if (len > 0.0) { x /= len; y /= len; z /= len; }
        return *this;
    }

public:
    double x;
    double y;
    double z;
};

inline AcGePoint3d AcGePoint3d::operator+(const AcGeVector3d& v) const {
    return AcGePoint3d(x + v.x, y + v.y, z + v.z);
}
inline AcGePoint3d AcGePoint3d::operator-(const AcGeVector3d& v) const {
    return AcGePoint3d(x - v.x, y - v.y, z - v.z);
}
inline AcGeVector3d AcGePoint3d::operator-(const AcGePoint3d& p) const {
    return AcGeVector3d(x - p.x, y - p.y, z - p.z);
}

} // namespace arx
} // namespace dxfrw

#endif // ARX_GE_H
