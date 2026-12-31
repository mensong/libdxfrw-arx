/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: entity wrappers                      **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/
/*!
 *  One wrapper class per DRW entity type, named as in ObjectARX. Each wrapper
 *  owns a DRW_* value object; read/write of DXF/DWG goes through it untouched.
 *  Angles follow ObjectARX conventions (radians) except where noted; the
 *  adapter converts to/from the DXF storage unit.
 */

#ifndef ARX_ENTITIES_H
#define ARX_ENTITIES_H

#include "arx_object.h"
#include "arx_ge.h"

namespace dxfrw {
namespace arx {

// conversion helpers between AcGe and DRW_Coord
inline AcGePoint3d P3(const DRW_Coord& c) { return AcGePoint3d(c.x, c.y, c.z); }
inline AcGeVector3d V3(const DRW_Coord& c) { return AcGeVector3d(c.x, c.y, c.z); }
inline void setP(DRW_Coord& c, const AcGePoint3d& p) { c.x = p.x; c.y = p.y; c.z = p.z; }
inline void setP(DRW_Coord& c, const AcGeVector3d& p) { c.x = p.x; c.y = p.y; c.z = p.z; }

//! Defines the mechanical members of an entity wrapper (put in a .cpp).
#define ARX_ENTITY_IMPL(Cls, WriteFn)                                         \
    const ArxClass* Cls::desc() {                                             \
        static const ArxClass c(#Cls, AcDbEntity::desc());                    \
        return &c;                                                            \
    }                                                                         \
    const ArxClass* Cls::isA() const { return Cls::desc(); }                  \
    Cls* Cls::cast(AcDbObject* obj) { return dynamic_cast<Cls*>(obj); }       \
    Acad::ErrorStatus Cls::writeTo(dxfRW* writer) {                           \
        return writer->WriteFn(&m_data) ? Acad::eOk : Acad::eInvalidInput;    \
    }                                                                         \
    DRW_Entity* Cls::drwEntity() { return &m_data; }

//! Declares the mechanical members of an entity wrapper.
#define ARX_ENTITY_DECL(Cls)                                                  \
    ARX_DECLARE_CLASS(Cls, AcDbEntity)                                        \
    Acad::ErrorStatus writeTo(dxfRW* writer);                                 \
    virtual DRW_Entity* drwEntity();

//! Declares the copy-from-DRW constructor the reader uses.
#define ARX_ENTITY_DRW_CTOR(Cls, DrwCls) explicit Cls(const DrwCls& data) : m_data(data) {}

class AcDbPoint : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbPoint)
    AcDbPoint();
    explicit AcDbPoint(const AcGePoint3d& pos);

    AcGePoint3d position() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setPosition(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, p);
        return Acad::eOk;
    }
    double thickness() const { return m_data.thickness; }
    Acad::ErrorStatus setThickness(double t) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.thickness = t;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbPoint, DRW_Point)
private:
    DRW_Point m_data;
};

class AcDbLine : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbLine)
    AcDbLine();
    AcDbLine(const AcGePoint3d& p1, const AcGePoint3d& p2);

    AcGePoint3d startPoint() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setStartPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, p);
        return Acad::eOk;
    }
    AcGePoint3d endPoint() const { return P3(m_data.secPoint); }
    Acad::ErrorStatus setEndPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.secPoint, p);
        return Acad::eOk;
    }
    double thickness() const { return m_data.thickness; }
    Acad::ErrorStatus setThickness(double t) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.thickness = t;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbLine, DRW_Line)
private:
    DRW_Line m_data;
};

//! Infinite ray. point2() is a second point on the ray, as stored in DXF.
class AcDbRay : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbRay)
    AcDbRay();

    AcGePoint3d point1() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setPoint1(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, p);
        return Acad::eOk;
    }
    AcGePoint3d point2() const { return P3(m_data.secPoint); }
    Acad::ErrorStatus setPoint2(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.secPoint, p);
        return Acad::eOk;
    }
    AcGeVector3d unitDir() const {
        AcGeVector3d d = P3(m_data.secPoint) - P3(m_data.basePoint);
        return d.normalize();
    }

    ARX_ENTITY_DRW_CTOR(AcDbRay, DRW_Ray)
private:
    DRW_Ray m_data;
};

class AcDbXline : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbXline)
    AcDbXline();

    AcGePoint3d point1() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setPoint1(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, p);
        return Acad::eOk;
    }
    AcGePoint3d point2() const { return P3(m_data.secPoint); }
    Acad::ErrorStatus setPoint2(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.secPoint, p);
        return Acad::eOk;
    }
    AcGeVector3d unitDir() const {
        AcGeVector3d d = P3(m_data.secPoint) - P3(m_data.basePoint);
        return d.normalize();
    }

    ARX_ENTITY_DRW_CTOR(AcDbXline, DRW_Xline)
private:
    DRW_Xline m_data;
};

class AcDbCircle : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbCircle)
    AcDbCircle();
    AcDbCircle(const AcGePoint3d& center, const AcGeVector3d& normal, double radius);

    AcGePoint3d center() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setCenter(const AcGePoint3d& c) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, c);
        return Acad::eOk;
    }
    double radius() const { return m_data.radious; }
    Acad::ErrorStatus setRadius(double r) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.radious = r;
        return Acad::eOk;
    }
    double thickness() const { return m_data.thickness; }
    Acad::ErrorStatus setThickness(double t) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.thickness = t;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbCircle, DRW_Circle)
private:
    DRW_Circle m_data;
};

//! Angles in radians, as in ObjectARX and as stored by DRW.
class AcDbArc : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbArc)
    AcDbArc();
    AcDbArc(const AcGePoint3d& center, double radius, double startAngle, double endAngle);

    AcGePoint3d center() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setCenter(const AcGePoint3d& c) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, c);
        return Acad::eOk;
    }
    double radius() const { return m_data.radious; }
    Acad::ErrorStatus setRadius(double r) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.radious = r;
        return Acad::eOk;
    }
    double startAngle() const { return m_data.staangle; }
    Acad::ErrorStatus setStartAngle(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.staangle = a;
        return Acad::eOk;
    }
    double endAngle() const { return m_data.endangle; }
    Acad::ErrorStatus setEndAngle(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.endangle = a;
        return Acad::eOk;
    }
    double thickness() const { return m_data.thickness; }
    Acad::ErrorStatus setThickness(double t) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.thickness = t;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbArc, DRW_Arc)
private:
    DRW_Arc m_data;
};

class AcDbEllipse : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbEllipse)
    AcDbEllipse();

    AcGePoint3d center() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setCenter(const AcGePoint3d& c) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, c);
        return Acad::eOk;
    }
    //! Major axis as a vector (DXF code 11); its length is the major radius.
    AcGeVector3d majorAxis() const { return V3(m_data.secPoint); }
    Acad::ErrorStatus setMajorAxis(const AcGeVector3d& v) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.secPoint, v);
        return Acad::eOk;
    }
    double radiusRatio() const { return m_data.ratio; }
    Acad::ErrorStatus setRadiusRatio(double r) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.ratio = r;
        return Acad::eOk;
    }
    double startParam() const { return m_data.staparam; }
    Acad::ErrorStatus setStartParam(double p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.staparam = p;
        return Acad::eOk;
    }
    double endParam() const { return m_data.endparam; }
    Acad::ErrorStatus setEndParam(double p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.endparam = p;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbEllipse, DRW_Ellipse)
private:
    DRW_Ellipse m_data;
};

//! Quadrilateral filled area (DXF TRACE).
class AcDbTrace : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbTrace)
    AcDbTrace();

    AcGePoint3d getVertexAt(unsigned int i) const {
        const DRW_Coord& c = i == 0 ? m_data.basePoint : i == 1 ? m_data.secPoint
                             : i == 2 ? m_data.thirdPoint : m_data.fourPoint;
        return P3(c);
    }
    Acad::ErrorStatus setVertexAt(unsigned int i, const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(i == 0 ? m_data.basePoint : i == 1 ? m_data.secPoint
             : i == 2 ? m_data.thirdPoint : m_data.fourPoint, p);
        return Acad::eOk;
    }
    double thickness() const { return m_data.thickness; }
    Acad::ErrorStatus setThickness(double t) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.thickness = t;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbTrace, DRW_Trace)
private:
    DRW_Trace m_data;
};

//! Filled solid (DXF SOLID).
class AcDbSolid : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbSolid)
    AcDbSolid();

    AcGePoint3d getVertexAt(unsigned int i) const {
        const DRW_Coord& c = i == 0 ? m_data.basePoint : i == 1 ? m_data.secPoint
                             : i == 2 ? m_data.thirdPoint : m_data.fourPoint;
        return P3(c);
    }
    Acad::ErrorStatus setVertexAt(unsigned int i, const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(i == 0 ? m_data.basePoint : i == 1 ? m_data.secPoint
             : i == 2 ? m_data.thirdPoint : m_data.fourPoint, p);
        return Acad::eOk;
    }
    double thickness() const { return m_data.thickness; }
    Acad::ErrorStatus setThickness(double t) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.thickness = t;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbSolid, DRW_Solid)
private:
    DRW_Solid m_data;
};

//! 3D face (ObjectARX AcDbFace, DXF 3DFACE).
class AcDbFace : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbFace)
    AcDbFace();

    AcGePoint3d getVertexAt(unsigned int i) const {
        const DRW_Coord& c = i == 0 ? m_data.basePoint : i == 1 ? m_data.secPoint
                             : i == 2 ? m_data.thirdPoint : m_data.fourPoint;
        return P3(c);
    }
    Acad::ErrorStatus setVertexAt(unsigned int i, const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(i == 0 ? m_data.basePoint : i == 1 ? m_data.secPoint
             : i == 2 ? m_data.thirdPoint : m_data.fourPoint, p);
        return Acad::eOk;
    }
    bool isEdgeVisibleAt(unsigned int i) const {
        int bit = 0x01 << i;
        return (m_data.invisibleflag & bit) == 0;
    }
    Acad::ErrorStatus setEdgeVisibilityAt(unsigned int i, bool visible) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        int bit = 0x01 << i;
        if (visible)
            m_data.invisibleflag &= ~bit;
        else
            m_data.invisibleflag |= bit;
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbFace, DRW_3Dface)
private:
    DRW_3Dface m_data;
};

//! Block reference (INSERT). The referenced block definition is resolved by
//! name, matching the DXF representation.
class AcDbBlockReference : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbBlockReference)
    AcDbBlockReference();
    AcDbBlockReference(const AcGePoint3d& position, const char* blockName);

    //! ObjectId of the referenced block definition; null when unresolvable.
    AcDbObjectId blockTableRecord() const;
    Acad::ErrorStatus setBlockTableRecord(const AcDbObjectId& id);
    Acad::ErrorStatus setBlockTableRecord(const char* name) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = name ? name : "";
        return Acad::eOk;
    }
    //! Name of the referenced block, as stored (low-level view of the above).
    const char* blockName() const { return m_data.name.c_str(); }

    AcGePoint3d position() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setPosition(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, p);
        return Acad::eOk;
    }
    //! Rotation in radians.
    double rotation() const { return m_data.angle; }
    Acad::ErrorStatus setRotation(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.angle = a;
        return Acad::eOk;
    }
    double xScale() const { return m_data.xscale; }
    Acad::ErrorStatus setXScale(double s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.xscale = s;
        return Acad::eOk;
    }
    double yScale() const { return m_data.yscale; }
    Acad::ErrorStatus setYScale(double s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.yscale = s;
        return Acad::eOk;
    }
    double zScale() const { return m_data.zscale; }
    Acad::ErrorStatus setZScale(double s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.zscale = s;
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbBlockReference, DRW_Insert)
private:
    DRW_Insert m_data;
};

//! Lightweight polyline (LWPOLYLINE).
class AcDbPolyline : public AcDbEntity {
public:
    struct Vertex {
        AcGePoint2d point;
        double bulge;
        double startWidth;
        double endWidth;
        Vertex() : bulge(0.0), startWidth(0.0), endWidth(0.0) {}
    };

    ARX_ENTITY_DECL(AcDbPolyline)
    AcDbPolyline();

    unsigned int numVerts() const { return (unsigned int)m_data.vertlist.size(); }
    Acad::ErrorStatus getVertexAt(unsigned int i, Vertex& v) const;
    Acad::ErrorStatus setVertexAt(unsigned int i, const Vertex& v);
    Acad::ErrorStatus addVertexAt(const AcGePoint2d& pt, double bulge = 0.0,
                                  double startWidth = 0.0, double endWidth = 0.0) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        DRW_Vertex2D vert;
        vert.x = pt.x;
        vert.y = pt.y;
        vert.bulge = bulge;
        vert.stawidth = startWidth;
        vert.endwidth = endWidth;
        m_data.addVertex(vert);
        m_data.vertexnum = (int)m_data.vertlist.size();
        return Acad::eOk;
    }
    bool isClosed() const { return (m_data.flags & 0x01) != 0; }
    Acad::ErrorStatus setClosed(bool closed) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        if (closed)
            m_data.flags |= 0x01;
        else
            m_data.flags &= ~0x01;
        return Acad::eOk;
    }
    double constantWidth() const { return m_data.width; }
    Acad::ErrorStatus setConstantWidth(double w) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.width = w;
        return Acad::eOk;
    }
    double elevation() const { return m_data.elevation; }
    Acad::ErrorStatus setElevation(double e) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.elevation = e;
        return Acad::eOk;
    }
    double thickness() const { return m_data.thickness; }
    Acad::ErrorStatus setThickness(double t) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.thickness = t;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbPolyline, DRW_LWPolyline)
private:
    DRW_LWPolyline m_data;
};

//! Heavy 2D polyline (POLYLINE/VERTEX).
class AcDb2dPolyline : public AcDbEntity {
public:
    struct Vertex {
        AcGePoint3d point;
        double bulge;
        double startWidth;
        double endWidth;
        int flags;
        Vertex() : bulge(0.0), startWidth(0.0), endWidth(0.0), flags(0) {}
    };

    ARX_ENTITY_DECL(AcDb2dPolyline)
    AcDb2dPolyline();

    unsigned int numVerts() const { return (unsigned int)m_data.vertlist.size(); }
    Acad::ErrorStatus getVertexAt(unsigned int i, Vertex& v) const;
    Acad::ErrorStatus setVertexAt(unsigned int i, const Vertex& v);
    Acad::ErrorStatus addVertexAt(const AcGePoint3d& pt, double bulge = 0.0,
                                  double startWidth = 0.0, double endWidth = 0.0) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        DRW_Vertex vert(pt.x, pt.y, pt.z, bulge);
        vert.stawidth = startWidth;
        vert.endwidth = endWidth;
        m_data.addVertex(vert);
        return Acad::eOk;
    }
    bool isClosed() const { return (m_data.flags & 0x01) != 0; }
    Acad::ErrorStatus setClosed(bool closed) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        if (closed)
            m_data.flags |= 0x01;
        else
            m_data.flags &= ~0x01;
        return Acad::eOk;
    }
    double defaultStartWidth() const { return m_data.defstawidth; }
    Acad::ErrorStatus setDefaultStartWidth(double w) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.defstawidth = w;
        return Acad::eOk;
    }
    double defaultEndWidth() const { return m_data.defendwidth; }
    Acad::ErrorStatus setDefaultEndWidth(double w) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.defendwidth = w;
        return Acad::eOk;
    }
    double elevation() const { return m_data.basePoint.z; }
    Acad::ErrorStatus setElevation(double e) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.basePoint.z = e;
        return Acad::eOk;
    }
    double thickness() const { return m_data.thickness; }
    Acad::ErrorStatus setThickness(double t) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.thickness = t;
        return Acad::eOk;
    }
    AcGeVector3d normal() const { return V3(m_data.extPoint); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.extPoint, n);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDb2dPolyline, DRW_Polyline)
private:
    DRW_Polyline m_data;
};

class AcDbSpline : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbSpline)
    AcDbSpline();

    int degree() const { return m_data.degree; }
    Acad::ErrorStatus setDegree(int d) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.degree = d;
        return Acad::eOk;
    }
    bool isClosed() const { return (m_data.flags & 0x01) != 0; }
    Acad::ErrorStatus setClosed(bool closed) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        if (closed)
            m_data.flags |= 0x01;
        else
            m_data.flags &= ~0x01;
        return Acad::eOk;
    }
    unsigned int numControlPoints() const { return (unsigned int)m_data.controllist.size(); }
    AcGePoint3d getControlPointAt(unsigned int i) const { return P3(*m_data.controllist.at(i)); }
    Acad::ErrorStatus setControlPointAt(unsigned int i, const AcGePoint3d& p);
    Acad::ErrorStatus addControlPoint(const AcGePoint3d& p);
    unsigned int numKnots() const { return (unsigned int)m_data.knotslist.size(); }
    double getKnotAt(unsigned int i) const { return m_data.knotslist.at(i); }
    Acad::ErrorStatus addKnot(double k) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.knotslist.push_back(k);
        m_data.nknots = (dint32)m_data.knotslist.size();
        return Acad::eOk;
    }
    unsigned int numFitPoints() const { return (unsigned int)m_data.fitlist.size(); }
    AcGePoint3d getFitPointAt(unsigned int i) const { return P3(*m_data.fitlist.at(i)); }
    Acad::ErrorStatus addFitPoint(const AcGePoint3d& p);
    AcGeVector3d normal() const { return V3(m_data.normalVec); }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.normalVec, n);
        return Acad::eOk;
    }
    AcGeVector3d startTangent() const { return V3(m_data.tgStart); }
    Acad::ErrorStatus setStartTangent(const AcGeVector3d& v) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.tgStart, v);
        return Acad::eOk;
    }
    AcGeVector3d endTangent() const { return V3(m_data.tgEnd); }
    Acad::ErrorStatus setEndTangent(const AcGeVector3d& v) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.tgEnd, v);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbSpline, DRW_Spline)
private:
    DRW_Spline m_data;
    DRW_Owned<DRW_Coord> m_owned; //!< keeps API-added points alive (DRW keeps its own private)
};

class AcDbText : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbText)
    AcDbText();
    AcDbText(const AcGePoint3d& position, const char* text, double height);

    const char* textString() const { return m_data.text.c_str(); }
    Acad::ErrorStatus setTextString(const char* s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.text = s ? s : "";
        return Acad::eOk;
    }
    AcGePoint3d position() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setPosition(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, p);
        return Acad::eOk;
    }
    //! Second alignment point, used when the alignment is Aligned or Fit.
    AcGePoint3d secondPoint() const { return P3(m_data.secPoint); }
    Acad::ErrorStatus setSecondPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.secPoint, p);
        return Acad::eOk;
    }
    double textHeight() const { return m_data.height; }
    Acad::ErrorStatus setTextHeight(double h) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.height = h;
        return Acad::eOk;
    }
    //! Rotation in radians (DXF stores degrees; the adapter converts).
    double rotation() const { return m_data.angle / ARAD; }
    Acad::ErrorStatus setRotation(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.angle = a * ARAD;
        return Acad::eOk;
    }
    double widthFactor() const { return m_data.widthscale; }
    Acad::ErrorStatus setWidthFactor(double w) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.widthscale = w;
        return Acad::eOk;
    }
    //! Oblique angle in radians (DXF stores degrees; the adapter converts).
    double obliqueAngle() const { return m_data.oblique / ARAD; }
    Acad::ErrorStatus setObliqueAngle(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.oblique = a * ARAD;
        return Acad::eOk;
    }
    const char* styleName() const { return m_data.style.c_str(); }
    Acad::ErrorStatus setStyleName(const char* s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.style = s ? s : "STANDARD";
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbText, DRW_Text)
private:
    DRW_Text m_data;
};

class AcDbMText : public AcDbEntity {
public:
    //! Attachment points, same values as ObjectARX and DRW_MText::Attach.
    enum AttachmentPoint {
        kTopLeft = 1,
        kTopCenter = 2,
        kTopRight = 3,
        kMiddleLeft = 4,
        kMiddleCenter = 5,
        kMiddleRight = 6,
        kBottomLeft = 7,
        kBottomCenter = 8,
        kBottomRight = 9
    };

    ARX_ENTITY_DECL(AcDbMText)
    AcDbMText();

    const char* contents() const { return m_data.text.c_str(); }
    Acad::ErrorStatus setContents(const char* s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.text = s ? s : "";
        return Acad::eOk;
    }
    AcGePoint3d location() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setLocation(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, p);
        return Acad::eOk;
    }
    double textHeight() const { return m_data.height; }
    Acad::ErrorStatus setTextHeight(double h) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.height = h;
        return Acad::eOk;
    }
    //! Column width (DXF code 41, stored by DRW in widthscale).
    double width() const { return m_data.widthscale; }
    Acad::ErrorStatus setWidth(double w) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.widthscale = w;
        return Acad::eOk;
    }
    AttachmentPoint attachment() const { return (AttachmentPoint)m_data.alignV; }
    Acad::ErrorStatus setAttachment(AttachmentPoint a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.alignV = (DRW_Text::VAlign)a;
        return Acad::eOk;
    }
    //! Rotation in radians (DXF stores degrees; the adapter converts).
    double rotation() const { return m_data.angle / ARAD; }
    Acad::ErrorStatus setRotation(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.angle = a * ARAD;
        return Acad::eOk;
    }
    const char* styleName() const { return m_data.style.c_str(); }
    Acad::ErrorStatus setStyleName(const char* s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.style = s ? s : "STANDARD";
        return Acad::eOk;
    }
    double lineSpacingFactor() const { return m_data.interlin; }
    Acad::ErrorStatus setLineSpacingFactor(double f) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.interlin = f;
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbMText, DRW_MText)
private:
    DRW_MText m_data;
};

//! Hatch. The loop-level API is a documented passthrough to DRW structures.
class AcDbHatch : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbHatch)
    AcDbHatch();

    const char* patternName() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setPatternName(const char* s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = s ? s : "SOLID";
        return Acad::eOk;
    }
    bool isSolidFill() const { return m_data.solid != 0; }
    Acad::ErrorStatus setSolidFill(bool solid) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.solid = solid ? 1 : 0;
        return Acad::eOk;
    }
    //! Pattern angle in radians (DXF stores degrees; the adapter converts).
    double patternAngle() const { return m_data.angle / ARAD; }
    Acad::ErrorStatus setPatternAngle(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.angle = a * ARAD;
        return Acad::eOk;
    }
    double patternScale() const { return m_data.scale; }
    Acad::ErrorStatus setPatternScale(double s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.scale = s;
        return Acad::eOk;
    }
    bool isAssociative() const { return m_data.associative != 0; }
    Acad::ErrorStatus setAssociative(bool assoc) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.associative = assoc ? 1 : 0;
        return Acad::eOk;
    }
    unsigned int numLoops() const { return (unsigned int)m_data.looplist.size(); }
    //! Low-level access to a boundary loop (DRW passthrough).
    DRW_HatchLoop* getLoopAt(unsigned int i) { return m_data.looplist.at(i); }
    const DRW_HatchLoop* getLoopAt(unsigned int i) const { return m_data.looplist.at(i); }
    Acad::ErrorStatus appendLoop(DRW_HatchLoop* loop) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.appendLoop(loop);
        m_data.loopsnum = (int)m_data.looplist.size();
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbHatch, DRW_Hatch)
private:
    DRW_Hatch m_data;
};

class AcDbLeader : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbLeader)
    AcDbLeader();

    unsigned int numVertices() const { return (unsigned int)m_data.vertexlist.size(); }
    AcGePoint3d vertexAt(unsigned int i) const { return P3(*m_data.vertexlist.at(i)); }
    Acad::ErrorStatus appendVertex(const AcGePoint3d& p);
    bool hasArrowhead() const { return m_data.arrow != 0; }
    Acad::ErrorStatus enableArrowhead(bool b) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.arrow = b ? 1 : 0;
        return Acad::eOk;
    }
    const char* styleName() const { return m_data.style.c_str(); }
    Acad::ErrorStatus setStyleName(const char* s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.style = s ? s : "STANDARD";
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbLeader, DRW_Leader)
private:
    DRW_Leader m_data;
    DRW_Owned<DRW_Coord> m_owned; //!< keeps API-added vertices alive (DRW keeps its own private)
};

class AcDbViewport : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbViewport)
    AcDbViewport();

    double width() const { return m_data.pswidth; }
    Acad::ErrorStatus setWidth(double w) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.pswidth = w;
        return Acad::eOk;
    }
    double height() const { return m_data.psheight; }
    Acad::ErrorStatus setHeight(double h) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.psheight = h;
        return Acad::eOk;
    }
    AcGePoint2d viewCenter() const { return AcGePoint2d(m_data.centerPX, m_data.centerPY); }
    Acad::ErrorStatus setViewCenter(const AcGePoint2d& c) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.centerPX = c.x;
        m_data.centerPY = c.y;
        return Acad::eOk;
    }
    int number() const { return m_data.vpID; }
    Acad::ErrorStatus setNumber(int n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.vpID = n;
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbViewport, DRW_Viewport)
private:
    DRW_Viewport m_data;
};

//! Raster image entity; its definition is resolved by handle (code 340 ref).
class AcDbRasterImage : public AcDbEntity {
public:
    ARX_ENTITY_DECL(AcDbRasterImage)
    AcDbRasterImage();

    AcGePoint3d position() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setPosition(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.basePoint, p);
        return Acad::eOk;
    }
    AcGeVector3d uVector() const { return V3(m_data.secPoint); }
    Acad::ErrorStatus setUVector(const AcGeVector3d& v) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.secPoint, v);
        return Acad::eOk;
    }
    AcGeVector3d vVector() const { return V3(m_data.vVector); }
    Acad::ErrorStatus setVVector(const AcGeVector3d& v) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        setP(m_data.vVector, v);
        return Acad::eOk;
    }
    AcGePoint2d imageSizePixels() const { return AcGePoint2d(m_data.sizeu, m_data.sizev); }
    Acad::ErrorStatus setImageSizePixels(const AcGePoint2d& s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.sizeu = s.x;
        m_data.sizev = s.y;
        return Acad::eOk;
    }
    int brightness() const { return m_data.brightness; }
    Acad::ErrorStatus setBrightness(int b) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.brightness = b;
        return Acad::eOk;
    }
    int contrast() const { return m_data.contrast; }
    Acad::ErrorStatus setContrast(int c) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.contrast = c;
        return Acad::eOk;
    }
    int fade() const { return m_data.fade; }
    Acad::ErrorStatus setFade(int f) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.fade = f;
        return Acad::eOk;
    }
    //! ObjectId of the image definition this entity references (resolved by
    //! the stored hard-reference handle); null when unresolvable.
    AcDbObjectId imageDefId() const;

    ARX_ENTITY_DRW_CTOR(AcDbRasterImage, DRW_Image)
private:
    DRW_Image m_data;
};

//! Raster image definition (an OBJECTS-section object, not an entity).
class AcDbRasterImageDef : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbRasterImageDef, AcDbObject)
    AcDbRasterImageDef() { m_data.reset(); }
    explicit AcDbRasterImageDef(const DRW_ImageDef& data) : m_data(data) {}

    //! Image file name (DXF code 1).
    const char* name() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setName(const char* n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = n ? n : "";
        return Acad::eOk;
    }
    AcGePoint2d imageSizePixels() const { return AcGePoint2d(m_data.u, m_data.v); }
    Acad::ErrorStatus setImageSizePixels(const AcGePoint2d& s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.u = s.x;
        m_data.v = s.y;
        return Acad::eOk;
    }
    bool isLoaded() const { return m_data.loaded != 0; }
    Acad::ErrorStatus setLoaded(bool loaded) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.loaded = loaded ? 1 : 0;
        return Acad::eOk;
    }
    DRW_ImageDef* drwData() { return &m_data; }

private:
    DRW_ImageDef m_data;
};

//! Base class for all dimension wrappers. Common fields live in each
//! subclass's own DRW_DimXxx; the base reaches them through drwDimData().
class AcDbDimension : public AcDbEntity {
public:
    ARX_DECLARE_CLASS(AcDbDimension, AcDbEntity)

    const char* dimensionText() const {
        return const_cast<AcDbDimension*>(this)->drwDimData()->getText().c_str();
    }
    Acad::ErrorStatus setDimensionText(const char* s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        drwDimData()->setText(s ? s : "");
        return Acad::eOk;
    }
    AcGePoint3d textPosition() const {
        return P3(const_cast<AcDbDimension*>(this)->drwDimData()->getTextPoint());
    }
    Acad::ErrorStatus setTextPosition(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        drwDimData()->setTextPoint(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    const char* styleName() const {
        return const_cast<AcDbDimension*>(this)->drwDimData()->getStyle().c_str();
    }
    Acad::ErrorStatus setStyleName(const char* s) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        drwDimData()->setStyle(s ? s : "STANDARD");
        return Acad::eOk;
    }
    AcGeVector3d normal() const {
        return V3(const_cast<AcDbDimension*>(this)->drwDimData()->getExtrusion());
    }
    Acad::ErrorStatus setNormal(const AcGeVector3d& n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        drwDimData()->setExtrusion(DRW_Coord(n.x, n.y, n.z));
        return Acad::eOk;
    }

protected:
    virtual DRW_Dimension* drwDimData() = 0;
};

class AcDbAlignedDimension : public AcDbDimension {
public:
    ARX_ENTITY_DECL(AcDbAlignedDimension)
    AcDbAlignedDimension();

    AcGePoint3d dimLinePoint() const { return P3(m_data.getDimPoint()); }
    Acad::ErrorStatus setDimLinePoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setDimPoint(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d xLine1Point() const { return P3(m_data.getDef1Point()); }
    Acad::ErrorStatus setXLine1Point(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setDef1Point(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d xLine2Point() const { return P3(m_data.getDef2Point()); }
    Acad::ErrorStatus setXLine2Point(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setDef2Point(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbAlignedDimension, DRW_Dimension)
protected:
    DRW_DimAligned m_data;
    DRW_Dimension* drwDimData() { return &m_data; }
};

//! Rotated (horizontal/vertical) linear dimension.
class AcDbRotatedDimension : public AcDbAlignedDimension {
public:
    ARX_ENTITY_DECL(AcDbRotatedDimension)
    AcDbRotatedDimension();

    //! Rotation angle in radians (DXF stores degrees; the adapter converts).
    double rotation() const { return m_data.getAngle() / ARAD; }
    Acad::ErrorStatus setRotation(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setAngle(a * ARAD);
        return Acad::eOk;
    }
    //! Oblique angle in radians (DXF stores degrees; the adapter converts).
    double oblique() const { return m_data.getOblique() / ARAD; }
    Acad::ErrorStatus setOblique(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setOblique(a * ARAD);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbRotatedDimension, DRW_Dimension)
protected:
    DRW_DimLinear m_data;
    DRW_Dimension* drwDimData() { return &m_data; }
};

class AcDbRadialDimension : public AcDbDimension {
public:
    ARX_ENTITY_DECL(AcDbRadialDimension)
    AcDbRadialDimension();

    AcGePoint3d centerPoint() const { return P3(m_data.getCenterPoint()); }
    Acad::ErrorStatus setCenterPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setCenterPoint(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d chordPoint() const { return P3(m_data.getDiameterPoint()); }
    Acad::ErrorStatus setChordPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setDiameterPoint(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    double leaderLength() const { return m_data.getLeaderLength(); }
    Acad::ErrorStatus setLeaderLength(double l) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setLeaderLength(l);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbRadialDimension, DRW_Dimension)
protected:
    DRW_DimRadial m_data;
    DRW_Dimension* drwDimData() { return &m_data; }
};

class AcDbDiametricDimension : public AcDbDimension {
public:
    ARX_ENTITY_DECL(AcDbDiametricDimension)
    AcDbDiametricDimension();

    AcGePoint3d chordPoint() const { return P3(m_data.getDiameter1Point()); }
    Acad::ErrorStatus setChordPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setDiameter1Point(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d farChordPoint() const { return P3(m_data.getDiameter2Point()); }
    Acad::ErrorStatus setFarChordPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setDiameter2Point(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    double leaderLength() const { return m_data.getLeaderLength(); }
    Acad::ErrorStatus setLeaderLength(double l) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setLeaderLength(l);
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbDiametricDimension, DRW_Dimension)
protected:
    DRW_DimDiametric m_data;
    DRW_Dimension* drwDimData() { return &m_data; }
};

class AcDb2LineAngularDimension : public AcDbDimension {
public:
    ARX_ENTITY_DECL(AcDb2LineAngularDimension)
    AcDb2LineAngularDimension();

    AcGePoint3d line1Start() const { return P3(m_data.getFirstLine1()); }
    Acad::ErrorStatus setLine1Start(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setFirstLine1(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d line1End() const { return P3(m_data.getFirstLine2()); }
    Acad::ErrorStatus setLine1End(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setFirstLine2(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d line2Start() const { return P3(m_data.getSecondLine1()); }
    Acad::ErrorStatus setLine2Start(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setSecondLine1(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d line2End() const { return P3(m_data.getSecondLine2()); }
    Acad::ErrorStatus setLine2End(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setSecondLine2(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d arcPoint() const { return P3(m_data.getDimPoint()); }
    Acad::ErrorStatus setArcPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setDimPoint(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDb2LineAngularDimension, DRW_Dimension)
protected:
    DRW_DimAngular m_data;
    DRW_Dimension* drwDimData() { return &m_data; }
};

class AcDb3PointAngularDimension : public AcDbDimension {
public:
    ARX_ENTITY_DECL(AcDb3PointAngularDimension)
    AcDb3PointAngularDimension();

    AcGePoint3d line1Point() const { return P3(m_data.getFirstLine()); }
    Acad::ErrorStatus setLine1Point(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setFirstLine(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d line2Point() const { return P3(m_data.getSecondLine()); }
    Acad::ErrorStatus setLine2Point(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setSecondLine(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d centerPoint() const { return P3(m_data.getVertexPoint()); }
    Acad::ErrorStatus setCenterPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.SetVertexPoint(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d arcPoint() const { return P3(m_data.getDimPoint()); }
    Acad::ErrorStatus setArcPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setDimPoint(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDb3PointAngularDimension, DRW_Dimension)
protected:
    DRW_DimAngular3p m_data;
    DRW_Dimension* drwDimData() { return &m_data; }
};

class AcDbOrdinateDimension : public AcDbDimension {
public:
    ARX_ENTITY_DECL(AcDbOrdinateDimension)
    AcDbOrdinateDimension();

    AcGePoint3d origin() const { return P3(m_data.getOriginPoint()); }
    Acad::ErrorStatus setOrigin(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setOriginPoint(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d featureLocation() const { return P3(m_data.getFirstLine()); }
    Acad::ErrorStatus setFeatureLocation(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setFirstLine(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }
    AcGePoint3d leaderEndPoint() const { return P3(m_data.getSecondLine()); }
    Acad::ErrorStatus setLeaderEndPoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.setSecondLine(DRW_Coord(p.x, p.y, p.z));
        return Acad::eOk;
    }

    ARX_ENTITY_DRW_CTOR(AcDbOrdinateDimension, DRW_Dimension)
protected:
    DRW_DimOrdinate m_data;
    DRW_Dimension* drwDimData() { return &m_data; }
};

} // namespace arx
} // namespace dxfrw

#endif // ARX_ENTITIES_H
