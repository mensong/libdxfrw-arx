/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: write side (DRW_Interface exporter)  **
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

#include <map>
#include <string>
#include <vector>

namespace dxfrw {
namespace arx {

//! Exports the in-memory database through dxfRW's pull-style write callbacks
//! (internal).
class ArxWriter : public DRW_Interface {
public:
    ArxWriter(dxfRW* dxf, AcDbDatabase* db) : m_dxf(dxf), m_db(db) {}

    void writeHeader(DRW_Header& data) {
        // dxfRW owns its local DRW_Header and deletes the variants on return,
        // so hand over fresh copies.
        std::map<std::string, DRW_Variant*>::const_iterator it;
        for (it = m_db->m_header.vars.begin(); it != m_db->m_header.vars.end(); ++it)
            data.vars[it->first] = new DRW_Variant(*(it->second));
    }

    void writeLTypes() {
        std::vector<AcDbLinetypeTableRecord*>& list = m_db->m_linetypeTable->entries();
        for (size_t i = 0; i < list.size(); ++i)
            if (!list.at(i)->isErased())
                m_dxf->writeLineType(list.at(i)->drwData());
    }

    void writeLayers() {
        std::vector<AcDbLayerTableRecord*>& list = m_db->m_layerTable->entries();
        for (size_t i = 0; i < list.size(); ++i)
            if (!list.at(i)->isErased())
                m_dxf->writeLayer(list.at(i)->drwData());
    }

    void writeTextstyles() {
        std::vector<AcDbTextStyleTableRecord*>& list = m_db->m_textStyleTable->entries();
        for (size_t i = 0; i < list.size(); ++i)
            if (!list.at(i)->isErased())
                m_dxf->writeTextstyle(list.at(i)->drwData());
    }

    void writeVports() {
        std::vector<AcDbViewportTableRecord*>& list = m_db->m_viewportTable->entries();
        for (size_t i = 0; i < list.size(); ++i)
            if (!list.at(i)->isErased())
                m_dxf->writeVport(list.at(i)->drwData());
    }

    void writeDimstyles() {
        std::vector<AcDbDimStyleTableRecord*>& list = m_db->m_dimStyleTable->entries();
        for (size_t i = 0; i < list.size(); ++i)
            if (!list.at(i)->isErased())
                m_dxf->writeDimstyle(list.at(i)->drwData());
    }

    void writeAppId() {
        std::vector<AcDbRegAppTableRecord*>& list = m_db->m_regAppTable->entries();
        for (size_t i = 0; i < list.size(); ++i)
            if (!list.at(i)->isErased())
                m_dxf->writeAppId(list.at(i)->drwData());
    }

    void writeBlockRecords() {
        std::vector<AcDbBlockTableRecord*>& list = m_db->m_blockTable->entries();
        for (size_t i = 0; i < list.size(); ++i)
            if (!list.at(i)->isErased())
                m_dxf->writeBlockRecord(list.at(i)->name());
    }

    void writeBlocks() {
        std::vector<AcDbBlockTableRecord*>& list = m_db->m_blockTable->entries();
        for (size_t i = 0; i < list.size(); ++i) {
            AcDbBlockTableRecord* rec = list.at(i);
            if (rec->isErased() || rec == m_db->m_modelSpace || rec == m_db->m_paperSpace)
                continue;
            m_dxf->writeBlock(rec->drwData());
            writeEntitiesOf(rec);
        }
    }

    void writeEntities() {
        writeEntitiesOf(m_db->m_modelSpace);
        writeEntitiesOf(m_db->m_paperSpace);
    }

    // read side is unused while writing
    void addHeader(const DRW_Header*) {}
    void addLType(const DRW_LType&) {}
    void addLayer(const DRW_Layer&) {}
    void addDimStyle(const DRW_Dimstyle&) {}
    void addVport(const DRW_Vport&) {}
    void addTextStyle(const DRW_Textstyle&) {}
    void addAppId(const DRW_AppId&) {}
    void addBlock(const DRW_Block&) {}
    void setBlock(const int) {}
    void endBlock() {}
    void addPoint(const DRW_Point&) {}
    void addLine(const DRW_Line&) {}
    void addRay(const DRW_Ray&) {}
    void addXline(const DRW_Xline&) {}
    void addArc(const DRW_Arc&) {}
    void addCircle(const DRW_Circle&) {}
    void addEllipse(const DRW_Ellipse&) {}
    void addLWPolyline(const DRW_LWPolyline&) {}
    void addPolyline(const DRW_Polyline&) {}
    void addSpline(const DRW_Spline*) {}
    void addKnot(const DRW_Entity&) {}
    void addInsert(const DRW_Insert&) {}
    void addTrace(const DRW_Trace&) {}
    void add3dFace(const DRW_3Dface&) {}
    void addSolid(const DRW_Solid&) {}
    void addMText(const DRW_MText&) {}
    void addText(const DRW_Text&) {}
    void addDimAlign(const DRW_DimAligned*) {}
    void addDimLinear(const DRW_DimLinear*) {}
    void addDimRadial(const DRW_DimRadial*) {}
    void addDimDiametric(const DRW_DimDiametric*) {}
    void addDimAngular(const DRW_DimAngular*) {}
    void addDimAngular3P(const DRW_DimAngular3p*) {}
    void addDimOrdinate(const DRW_DimOrdinate*) {}
    void addLeader(const DRW_Leader*) {}
    void addHatch(const DRW_Hatch*) {}
    void addViewport(const DRW_Viewport&) {}
    void addImage(const DRW_Image*) {}
    void linkImage(const DRW_ImageDef*) {}
    void addComment(const char*) {}

private:
    void writeEntitiesOf(AcDbBlockTableRecord* rec) {
        std::vector<AcDbEntity*>& list = rec->entities();
        for (size_t i = 0; i < list.size(); ++i)
            if (!list.at(i)->isErased())
                list.at(i)->writeTo(m_dxf);
    }

    dxfRW* m_dxf;
    AcDbDatabase* m_db;
};

Acad::ErrorStatus AcDbDatabase::saveAs(const char* fileName, DRW::Version ver, bool binary) {
    if (!fileName)
        return Acad::eInvalidInput;
    dxfRW dxf(fileName);
    ArxWriter writer(&dxf, this);
    if (!dxf.write(&writer, ver, binary))
        return Acad::eInvalidFile;
    m_version = ver;
    return Acad::eOk;
}

} // namespace arx
} // namespace dxfrw
