/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: entity wrapper implementations       **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

#include "arx_database.h"
#include "libdxfrw.h"

namespace dxfrw {
namespace arx {

// --- ctors ---------------------------------------------------------------

AcDbPoint::AcDbPoint() { /* DRW_Point defaults */ }
AcDbPoint::AcDbPoint(const AcGePoint3d& pos) { setP(m_data.basePoint, pos); }

AcDbLine::AcDbLine() { m_data.secPoint.z = 0.0; }
AcDbLine::AcDbLine(const AcGePoint3d& p1, const AcGePoint3d& p2) {
    setP(m_data.basePoint, p1);
    setP(m_data.secPoint, p2);
}

AcDbRay::AcDbRay() {}
AcDbXline::AcDbXline() {}

AcDbCircle::AcDbCircle() {}
AcDbCircle::AcDbCircle(const AcGePoint3d& center, const AcGeVector3d& normal, double radius) {
    setP(m_data.basePoint, center);
    setP(m_data.extPoint, normal);
    m_data.radious = radius;
}

AcDbArc::AcDbArc() {}
AcDbArc::AcDbArc(const AcGePoint3d& center, double radius, double startAngle, double endAngle) {
    setP(m_data.basePoint, center);
    m_data.radious = radius;
    m_data.staangle = startAngle;
    m_data.endangle = endAngle;
}

AcDbEllipse::AcDbEllipse() {}
AcDbTrace::AcDbTrace() {}
AcDbSolid::AcDbSolid() {}
AcDbFace::AcDbFace() {}

AcDbBlockReference::AcDbBlockReference() {}
AcDbBlockReference::AcDbBlockReference(const AcGePoint3d& position, const char* blockName) {
    setP(m_data.basePoint, position);
    m_data.name = blockName ? blockName : "";
}

AcDbPolyline::AcDbPolyline() {}
AcDb2dPolyline::AcDb2dPolyline() {}
AcDbSpline::AcDbSpline() {}

AcDbText::AcDbText() {}
AcDbText::AcDbText(const AcGePoint3d& position, const char* text, double height) {
    setP(m_data.basePoint, position);
    m_data.text = text ? text : "";
    m_data.height = height;
}

AcDbMText::AcDbMText() {}
AcDbHatch::AcDbHatch() {}
AcDbLeader::AcDbLeader() {}
AcDbViewport::AcDbViewport() {}
AcDbRasterImage::AcDbRasterImage() {}

AcDbAlignedDimension::AcDbAlignedDimension() { m_data.eType = DRW::DIMALIGNED; m_data.type = 1; }
AcDbRotatedDimension::AcDbRotatedDimension() { m_data.eType = DRW::DIMLINEAR; m_data.type = 0; }
AcDbRadialDimension::AcDbRadialDimension() { m_data.eType = DRW::DIMRADIAL; m_data.type = 4; }
AcDbDiametricDimension::AcDbDiametricDimension() { m_data.eType = DRW::DIMDIAMETRIC; m_data.type = 3; }
AcDb2LineAngularDimension::AcDb2LineAngularDimension() { m_data.eType = DRW::DIMANGULAR; m_data.type = 2; }
AcDb3PointAngularDimension::AcDb3PointAngularDimension() { m_data.eType = DRW::DIMANGULAR3P; m_data.type = 5; }
AcDbOrdinateDimension::AcDbOrdinateDimension() { m_data.eType = DRW::DIMORDINATE; m_data.type = 6; }

// --- vertex / point list accessors ---------------------------------------

Acad::ErrorStatus AcDbPolyline::getVertexAt(unsigned int i, Vertex& v) const {
    if (i >= m_data.vertlist.size())
        return Acad::eInvalidInput;
    const DRW_Vertex2D* d = m_data.vertlist.at(i);
    v.point = AcGePoint2d(d->x, d->y);
    v.bulge = d->bulge;
    v.startWidth = d->stawidth;
    v.endWidth = d->endwidth;
    return Acad::eOk;
}

Acad::ErrorStatus AcDbPolyline::setVertexAt(unsigned int i, const Vertex& v) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    if (i >= m_data.vertlist.size())
        return Acad::eInvalidInput;
    DRW_Vertex2D* d = m_data.vertlist.at(i);
    d->x = v.point.x;
    d->y = v.point.y;
    d->bulge = v.bulge;
    d->stawidth = v.startWidth;
    d->endwidth = v.endWidth;
    return Acad::eOk;
}

Acad::ErrorStatus AcDb2dPolyline::getVertexAt(unsigned int i, Vertex& v) const {
    if (i >= m_data.vertlist.size())
        return Acad::eInvalidInput;
    const DRW_Vertex* d = m_data.vertlist.at(i);
    v.point = P3(d->basePoint);
    v.bulge = d->bulge;
    v.startWidth = d->stawidth;
    v.endWidth = d->endwidth;
    v.flags = d->flags;
    return Acad::eOk;
}

Acad::ErrorStatus AcDb2dPolyline::setVertexAt(unsigned int i, const Vertex& v) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    if (i >= m_data.vertlist.size())
        return Acad::eInvalidInput;
    DRW_Vertex* d = m_data.vertlist.at(i);
    setP(d->basePoint, v.point);
    d->bulge = v.bulge;
    d->stawidth = v.startWidth;
    d->endwidth = v.endWidth;
    d->flags = v.flags;
    return Acad::eOk;
}

Acad::ErrorStatus AcDbSpline::setControlPointAt(unsigned int i, const AcGePoint3d& p) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    if (i >= m_data.controllist.size())
        return Acad::eInvalidInput;
    setP(*m_data.controllist.at(i), p);
    return Acad::eOk;
}

Acad::ErrorStatus AcDbSpline::addControlPoint(const AcGePoint3d& p) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    m_data.controllist.push_back(m_owned.add(new DRW_Coord(p.x, p.y, p.z)));
    m_data.ncontrol = (dint32)m_data.controllist.size();
    return Acad::eOk;
}

Acad::ErrorStatus AcDbSpline::addFitPoint(const AcGePoint3d& p) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    m_data.fitlist.push_back(m_owned.add(new DRW_Coord(p.x, p.y, p.z)));
    m_data.nfit = (dint32)m_data.fitlist.size();
    return Acad::eOk;
}

Acad::ErrorStatus AcDbLeader::appendVertex(const AcGePoint3d& p) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    m_data.vertexlist.push_back(m_owned.add(new DRW_Coord(p.x, p.y, p.z)));
    m_data.vertnum = (int)m_data.vertexlist.size();
    return Acad::eOk;
}

// --- database-dependent members -------------------------------------------

AcDbObjectId AcDbBlockReference::blockTableRecord() const {
    AcDbDatabase* db = database();
    if (!db)
        return AcDbObjectId();
    return db->blockRecordIdByName(m_data.name.c_str());
}

Acad::ErrorStatus AcDbBlockReference::setBlockTableRecord(const AcDbObjectId& id) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    AcDbBlockTableRecord* rec =
        dynamic_cast<AcDbBlockTableRecord*>(id.objectPointer());
    if (!rec)
        return Acad::eNotThatKindOfClass;
    m_data.name = rec->name();
    return Acad::eOk;
}

AcDbObjectId AcDbRasterImage::imageDefId() const {
    AcDbDatabase* db = database();
    if (!db || m_data.ref == DRW::NoHandle)
        return AcDbObjectId();
    return db->objectIdByHandle(m_data.ref);
}

//! writeImage needs the image definition's file name, resolved by handle.
Acad::ErrorStatus AcDbRasterImage::writeTo(dxfRW* writer) {
    std::string defName;
    AcDbDatabase* db = database();
    if (db && m_data.ref != DRW::NoHandle) {
        AcDbRasterImageDef* def = dynamic_cast<AcDbRasterImageDef*>(db->objectByHandle(m_data.ref));
        if (def)
            defName = def->name();
    }
    return writer->writeImage(&m_data, defName) ? Acad::eOk : Acad::eInvalidInput;
}

const ArxClass* AcDbRasterImage::desc() {
    static const ArxClass c("AcDbRasterImage", AcDbEntity::desc());
    return &c;
}
const ArxClass* AcDbRasterImage::isA() const { return AcDbRasterImage::desc(); }
AcDbRasterImage* AcDbRasterImage::cast(AcDbObject* obj) { return dynamic_cast<AcDbRasterImage*>(obj); }
DRW_Entity* AcDbRasterImage::drwEntity() { return &m_data; }

// --- mechanical members ---------------------------------------------------

ARX_ENTITY_IMPL(AcDbPoint, writePoint)
ARX_ENTITY_IMPL(AcDbLine, writeLine)
ARX_ENTITY_IMPL(AcDbRay, writeRay)
ARX_ENTITY_IMPL(AcDbXline, writeXline)
ARX_ENTITY_IMPL(AcDbCircle, writeCircle)
ARX_ENTITY_IMPL(AcDbArc, writeArc)
ARX_ENTITY_IMPL(AcDbEllipse, writeEllipse)
ARX_ENTITY_IMPL(AcDbTrace, writeTrace)
ARX_ENTITY_IMPL(AcDbSolid, writeSolid)
ARX_ENTITY_IMPL(AcDbFace, write3dface)
ARX_ENTITY_IMPL(AcDbBlockReference, writeInsert)
ARX_ENTITY_IMPL(AcDbPolyline, writeLWPolyline)
ARX_ENTITY_IMPL(AcDb2dPolyline, writePolyline)
ARX_ENTITY_IMPL(AcDbSpline, writeSpline)
ARX_ENTITY_IMPL(AcDbText, writeText)
ARX_ENTITY_IMPL(AcDbMText, writeMText)
ARX_ENTITY_IMPL(AcDbHatch, writeHatch)
ARX_ENTITY_IMPL(AcDbLeader, writeLeader)
ARX_ENTITY_IMPL(AcDbViewport, writeViewport)
ARX_ENTITY_IMPL(AcDbAlignedDimension, writeDimension)
ARX_ENTITY_IMPL(AcDbRotatedDimension, writeDimension)
ARX_ENTITY_IMPL(AcDbRadialDimension, writeDimension)
ARX_ENTITY_IMPL(AcDbDiametricDimension, writeDimension)
ARX_ENTITY_IMPL(AcDb2LineAngularDimension, writeDimension)
ARX_ENTITY_IMPL(AcDb3PointAngularDimension, writeDimension)
ARX_ENTITY_IMPL(AcDbOrdinateDimension, writeDimension)

ARX_DEFINE_CLASS(AcDbDimension, AcDbEntity)
ARX_DEFINE_CLASS(AcDbRasterImageDef, AcDbObject)

} // namespace arx
} // namespace dxfrw
