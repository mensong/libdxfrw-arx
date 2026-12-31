/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: read side (DRW_Interface collector)  **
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
#include "libdwgr.h"

#include <cstring>
#include <map>
#include <string>

namespace dxfrw {
namespace arx {

//! Collects the DRW callback stream into the in-memory database (internal).
class ArxReader : public DRW_Interface {
public:
    explicit ArxReader(AcDbDatabase* db) : m_db(db), m_curBlock(0) {}

    // --- tables ------------------------------------------------------------

    void addHeader(const DRW_Header* data) { m_db->m_header = *data; }

    void addLType(const DRW_LType& data) {
        if (m_db->m_linetypeTable->has(data.name.c_str()))
            return;
        AcDbLinetypeTableRecord* rec = new AcDbLinetypeTableRecord(data);
        m_db->adoptObject(rec, data.handle);
        m_db->m_linetypeTable->entries().push_back(rec);
    }
    void addLayer(const DRW_Layer& data) {
        if (m_db->m_layerTable->has(data.name.c_str()))
            return;
        AcDbLayerTableRecord* rec = new AcDbLayerTableRecord(data);
        m_db->adoptObject(rec, data.handle);
        m_db->m_layerTable->entries().push_back(rec);
    }
    void addDimStyle(const DRW_Dimstyle& data) {
        if (m_db->m_dimStyleTable->has(data.name.c_str()))
            return;
        AcDbDimStyleTableRecord* rec = new AcDbDimStyleTableRecord(data);
        m_db->adoptObject(rec, data.handle);
        m_db->m_dimStyleTable->entries().push_back(rec);
    }
    void addVport(const DRW_Vport& data) {
        if (m_db->m_viewportTable->has(data.name.c_str()))
            return;
        AcDbViewportTableRecord* rec = new AcDbViewportTableRecord(data);
        m_db->adoptObject(rec, data.handle);
        m_db->m_viewportTable->entries().push_back(rec);
    }
    void addTextStyle(const DRW_Textstyle& data) {
        if (m_db->m_textStyleTable->has(data.name.c_str()))
            return;
        AcDbTextStyleTableRecord* rec = new AcDbTextStyleTableRecord(data);
        m_db->adoptObject(rec, data.handle);
        m_db->m_textStyleTable->entries().push_back(rec);
    }
    void addAppId(const DRW_AppId& data) {
        if (m_db->m_regAppTable->has(data.name.c_str()))
            return;
        AcDbRegAppTableRecord* rec = new AcDbRegAppTableRecord(data);
        m_db->adoptObject(rec, data.handle);
        m_db->m_regAppTable->entries().push_back(rec);
    }

    // --- blocks ------------------------------------------------------------

    void addBlock(const DRW_Block& data) {
        // Model/paper space blocks already exist; reuse them.
        AcDbBlockTableRecord* rec = 0;
        AcDbObjectId id = m_db->blockRecordIdByName(data.name.c_str());
        if (id.isValid()) {
            rec = dynamic_cast<AcDbBlockTableRecord*>(id.objectPointer());
        } else {
            rec = new AcDbBlockTableRecord(data.name.c_str());
            m_db->adoptObject(rec, data.handle);
            m_db->m_blockTable->entries().push_back(rec);
        }
        rec->drwData()->basePoint = data.basePoint;
        rec->drwData()->flags = data.flags;
        m_curBlock = rec;
    }
    void setBlock(const int handle) { (void)handle; }
    void endBlock() { m_curBlock = 0; }

    // --- entities ----------------------------------------------------------

    void addPoint(const DRW_Point& data) { addEntity(new AcDbPoint(data)); }
    void addLine(const DRW_Line& data) { addEntity(new AcDbLine(data)); }
    void addRay(const DRW_Ray& data) { addEntity(new AcDbRay(data)); }
    void addXline(const DRW_Xline& data) { addEntity(new AcDbXline(data)); }
    void addArc(const DRW_Arc& data) { addEntity(new AcDbArc(data)); }
    void addCircle(const DRW_Circle& data) { addEntity(new AcDbCircle(data)); }
    void addEllipse(const DRW_Ellipse& data) { addEntity(new AcDbEllipse(data)); }
    void addLWPolyline(const DRW_LWPolyline& data) { addEntity(new AcDbPolyline(data)); }
    void addPolyline(const DRW_Polyline& data) { addEntity(new AcDb2dPolyline(data)); }
    void addSpline(const DRW_Spline* data) { addEntity(new AcDbSpline(*data)); }
    void addKnot(const DRW_Entity& data) { (void)data; }
    void addInsert(const DRW_Insert& data) { addEntity(new AcDbBlockReference(data)); }
    void addTrace(const DRW_Trace& data) { addEntity(new AcDbTrace(data)); }
    void add3dFace(const DRW_3Dface& data) { addEntity(new AcDbFace(data)); }
    void addSolid(const DRW_Solid& data) { addEntity(new AcDbSolid(data)); }
    void addMText(const DRW_MText& data) { addEntity(new AcDbMText(data)); }
    void addText(const DRW_Text& data) { addEntity(new AcDbText(data)); }
    void addLeader(const DRW_Leader* data) { addEntity(new AcDbLeader(*data)); }
    void addHatch(const DRW_Hatch* data) { addEntity(new AcDbHatch(*data)); }
    void addViewport(const DRW_Viewport& data) { addEntity(new AcDbViewport(data)); }
    void addImage(const DRW_Image* data) { addEntity(new AcDbRasterImage(*data)); }

    void addDimAlign(const DRW_DimAligned* data) {
        if (data->eType == DRW::DIMLINEAR)
            addEntity(new AcDbRotatedDimension(*data));
        else
            addEntity(new AcDbAlignedDimension(*data));
    }
    void addDimLinear(const DRW_DimLinear* data) { addEntity(new AcDbRotatedDimension(*data)); }
    void addDimRadial(const DRW_DimRadial* data) { addEntity(new AcDbRadialDimension(*data)); }
    void addDimDiametric(const DRW_DimDiametric* data) { addEntity(new AcDbDiametricDimension(*data)); }
    void addDimAngular(const DRW_DimAngular* data) { addEntity(new AcDb2LineAngularDimension(*data)); }
    void addDimAngular3P(const DRW_DimAngular3p* data) { addEntity(new AcDb3PointAngularDimension(*data)); }
    void addDimOrdinate(const DRW_DimOrdinate* data) { addEntity(new AcDbOrdinateDimension(*data)); }

    void linkImage(const DRW_ImageDef* data) {
        AcDbRasterImageDef* def = new AcDbRasterImageDef(*data);
        m_db->adoptObject(def, data->handle);
        m_db->m_imageDefs.push_back(def);
    }

    void addComment(const char* comment) { (void)comment; }

    // write side is unused while reading
    void writeHeader(DRW_Header&) {}
    void writeBlocks() {}
    void writeBlockRecords() {}
    void writeEntities() {}
    void writeLTypes() {}
    void writeLayers() {}
    void writeTextstyles() {}
    void writeVports() {}
    void writeDimstyles() {}
    void writeAppId() {}

private:
    //! Copy-constructs the wrapper (DRW_Owned sharing keeps children alive
    //! after the parser's temporary dies) and files it into the drawing.
    template <class T>
    void addEntity(T* ent) {
        DRW_Entity* d = ent->drwEntity();
        AcDbHandle h = d->handle != DRW::NoHandle ? d->handle : 0;
        m_db->adoptObject(ent, h);
        m_db->attachEntity(ent, m_curBlock);
    }

    AcDbDatabase* m_db;
    AcDbBlockTableRecord* m_curBlock;
};

namespace {

//! Extracts the version from the $ACADVER header variable.
void parseVersion(DRW_Header& header, DRW::Version& version) {
    std::map<std::string, DRW_Variant*>::const_iterator it = header.vars.find("$ACADVER");
    if (it == header.vars.end() || it->second->type() != DRW_Variant::STRING)
        return;
    const std::string& s = it->second->content.s ? *it->second->content.s : std::string();
    if (s == "AC1006") version = DRW::AC1006;
    else if (s == "AC1009") version = DRW::AC1009;
    else if (s == "AC1012") version = DRW::AC1012;
    else if (s == "AC1014") version = DRW::AC1014;
    else if (s == "AC1015") version = DRW::AC1015;
    else if (s == "AC1018") version = DRW::AC1018;
    else if (s == "AC1021") version = DRW::AC1021;
    else if (s == "AC1024") version = DRW::AC1024;
    else if (s == "AC1027") version = DRW::AC1027;
    else if (s == "AC1032") version = DRW::AC1032;
}

} // namespace

Acad::ErrorStatus AcDbDatabase::readDxf(const char* fileName) {
    if (!fileName)
        return Acad::eInvalidInput;
    dxfRW dxf(fileName);
    ArxReader reader(this);
    if (!dxf.read(&reader, false))
        return Acad::eInvalidFile;
    parseVersion(m_header, m_version);
    return Acad::eOk;
}

Acad::ErrorStatus AcDbDatabase::readDwg(const char* fileName) {
    if (!fileName)
        return Acad::eInvalidInput;
    dwgR dwg(fileName);
    ArxReader reader(this);
    if (!dwg.read(&reader, false))
        return Acad::eInvalidFile;
    parseVersion(m_header, m_version);
    return Acad::eOk;
}

} // namespace arx
} // namespace dxfrw
