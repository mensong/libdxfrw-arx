/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: database                             **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

#ifndef ARX_DATABASE_H
#define ARX_DATABASE_H

#include <map>
#include <string>
#include <vector>

#include "arx_base.h"
#include "arx_ge.h"
#include "arx_object.h"
#include "arx_entities.h"
#include "arx_tables.h"
#include "drw_header.h"

namespace dxfrw {
namespace arx {

class ArxReader;
class ArxWriter;

//! In-memory drawing database. Reads a DXF (ascii or binary) or a DWG into
//! resident objects, lets applications traverse/modify them in ObjectARX
//! style, and writes DXF back out.
class AcDbDatabase {
public:
    AcDbDatabase();
    ~AcDbDatabase();

    //! Reads a DXF file (ascii or binary; format is detected automatically).
    Acad::ErrorStatus readDxf(const char* fileName);
    //! Reads a DWG file (read-only support).
    Acad::ErrorStatus readDwg(const char* fileName);
    //! Writes the database as DXF. Handles are reassigned by the writer, so
    //! handle values from the original file do not survive a save.
    Acad::ErrorStatus saveAs(const char* fileName, DRW::Version ver = DRW::AC1015,
                             bool binary = false);
    //! Version of the file last read (defaults to AC1015 for a fresh database).
    DRW::Version version() const { return m_version; }

    // symbol tables (each call opens the table for the requested mode)
    Acad::ErrorStatus getBlockTable(AcDbBlockTable*& rec, AcDb::OpenMode mode = AcDb::kForRead);
    Acad::ErrorStatus getLayerTable(AcDbLayerTable*& rec, AcDb::OpenMode mode = AcDb::kForRead);
    Acad::ErrorStatus getTextStyleTable(AcDbTextStyleTable*& rec, AcDb::OpenMode mode = AcDb::kForRead);
    Acad::ErrorStatus getDimStyleTable(AcDbDimStyleTable*& rec, AcDb::OpenMode mode = AcDb::kForRead);
    Acad::ErrorStatus getLinetypeTable(AcDbLinetypeTable*& rec, AcDb::OpenMode mode = AcDb::kForRead);
    Acad::ErrorStatus getViewportTable(AcDbViewportTable*& rec, AcDb::OpenMode mode = AcDb::kForRead);
    Acad::ErrorStatus getRegAppTable(AcDbRegAppTable*& rec, AcDb::OpenMode mode = AcDb::kForRead);

    //! Model space block definition; the caller must close() it.
    Acad::ErrorStatus openModelSpace(AcDbBlockTableRecord*& rec, AcDb::OpenMode mode = AcDb::kForRead);
    //! Paper space block definition; the caller must close() it.
    Acad::ErrorStatus openPaperSpace(AcDbBlockTableRecord*& rec, AcDb::OpenMode mode = AcDb::kForRead);
    //! Convenience: model space already opened kForRead. Still close() it.
    AcDbBlockTableRecord* modelSpace();
    //! Convenience: paper space already opened kForRead. Still close() it.
    AcDbBlockTableRecord* paperSpace();

    //! Opens the object referenced by id as T (ObjectARX acdbOpenObject style).
    template <class T>
    Acad::ErrorStatus openObject(T*& obj, AcDbObjectId id, AcDb::OpenMode mode = AcDb::kForRead,
                                 bool openErased = false) {
        obj = 0;
        if (id.isNull())
            return Acad::eNullObjectId;
        T* t = dynamic_cast<T*>(id.objectPointer());
        if (!t)
            return Acad::eNotThatKindOfClass;
        Acad::ErrorStatus es = t->open(mode, openErased);
        if (es != Acad::eOk)
            return es;
        obj = t;
        return Acad::eOk;
    }

    //! Resolves a handle to an object id; null id when the handle is unknown.
    AcDbObjectId objectIdByHandle(AcDbHandle h) const;
    //! Low-level: resolves a handle to the object itself; null when unknown.
    AcDbObject* objectByHandle(AcDbHandle h) const;
    //! Looks up a block definition by name and opens it.
    Acad::ErrorStatus openBlockTableRecord(const char* name, AcDbBlockTableRecord*& rec,
                                           AcDb::OpenMode mode = AcDb::kForRead);
    //! Block-definition id by name, without opening; null when unknown.
    AcDbObjectId blockRecordIdByName(const char* name) const;

    //! Appends an entity to a block definition (adopting it into the
    //! database first when necessary). Used by appendAcDbEntity().
    Acad::ErrorStatus appendEntityToBlock(AcDbBlockTableRecord* rec, AcDbEntity* ent);

    //! Registers an unowned object into this database and assigns it a
    //! handle (low-level; tables/blocks normally do this for you).
    Acad::ErrorStatus adoptObject(AcDbObject* obj, AcDbHandle requestedHandle = 0);

private:
    friend class ArxReader;
    friend class ArxWriter;
    friend Acad::ErrorStatus arxAdoptRecord(AcDbDatabase* db, AcDbObject* rec);

    void createDefaults();
    //! Files an entity into its owner block (null target: route by space).
    void attachEntity(AcDbEntity* ent, AcDbBlockTableRecord* target);
    AcDbHandle newHandle();

    std::vector<AcDbObject*> m_objects;            // owns everything
    std::map<AcDbHandle, AcDbObject*> m_byHandle;
    AcDbHandle m_nextHandle;

    AcDbBlockTable* m_blockTable;
    AcDbLayerTable* m_layerTable;
    AcDbTextStyleTable* m_textStyleTable;
    AcDbDimStyleTable* m_dimStyleTable;
    AcDbLinetypeTable* m_linetypeTable;
    AcDbViewportTable* m_viewportTable;
    AcDbRegAppTable* m_regAppTable;
    AcDbBlockTableRecord* m_modelSpace;
    AcDbBlockTableRecord* m_paperSpace;

    DRW_Header m_header;
    DRW::Version m_version;
    std::vector<AcDbObject*> m_imageDefs;          // AcDbRasterImageDef objects
};

//! Free-function ObjectARX openers (work on any AcDbDatabase instance).
template <class T>
inline Acad::ErrorStatus acdbOpenObject(T*& obj, AcDbObjectId id,
                                        AcDb::OpenMode mode = AcDb::kForRead) {
    obj = 0;
    if (id.isNull())
        return Acad::eNullObjectId;
    T* t = dynamic_cast<T*>(id.objectPointer());
    if (!t)
        return Acad::eNotThatKindOfClass;
    Acad::ErrorStatus es = t->open(mode);
    if (es != Acad::eOk)
        return es;
    obj = t;
    return Acad::eOk;
}

template <class T>
inline Acad::ErrorStatus acdbOpenAcDbEntity(T*& ent, AcDbObjectId id,
                                            AcDb::OpenMode mode = AcDb::kForRead) {
    return acdbOpenObject(ent, id, mode);
}

template <class T>
inline Acad::ErrorStatus acdbOpenAcDbObject(T*& obj, AcDbObjectId id,
                                            AcDb::OpenMode mode = AcDb::kForRead) {
    return acdbOpenObject(obj, id, mode);
}

} // namespace arx
} // namespace dxfrw

#endif // ARX_DATABASE_H
