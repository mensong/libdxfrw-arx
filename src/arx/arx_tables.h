/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: symbol tables, records, iterators    **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

#ifndef ARX_TABLES_H
#define ARX_TABLES_H

#include <vector>
#include <cstring>
#include <cstdlib>

#include "arx_object.h"
#include "arx_ge.h"

namespace dxfrw {
namespace arx {

class AcDbDatabase;
class AcDbEntity;
class AcDbBlockTableRecordIterator;

//! Adopts a freshly created record into the database (assigns handle,
//! takes ownership). Implemented in arx.cpp; used by table add().
Acad::ErrorStatus arxAdoptRecord(AcDbDatabase* db, AcDbObject* rec);

//! Generic symbol-table iterator, ObjectARX style.
template <class RecT>
class ArxTableIterator {
public:
    ArxTableIterator(const std::vector<RecT*>& list, bool atBeginning, bool skipDeleted)
        : m_list(list), m_skipDeleted(skipDeleted) {
        m_pos = atBeginning ? 0 : (int)list.size();
        skipErased();
    }

    bool done() const { return m_pos >= (int)m_list.size(); }

    Acad::ErrorStatus step() {
        if (done())
            return Acad::eInvalidInput;
        ++m_pos;
        skipErased();
        return Acad::eOk;
    }

    Acad::ErrorStatus getRecord(RecT*& rec, AcDb::OpenMode mode = AcDb::kForRead) {
        if (done())
            return Acad::eInvalidInput;
        rec = 0;
        Acad::ErrorStatus es = m_list.at(m_pos)->open(mode);
        if (es != Acad::eOk)
            return es;
        rec = m_list.at(m_pos);
        return Acad::eOk;
    }

private:
    void skipErased() {
        if (!m_skipDeleted)
            return;
        while (m_pos < (int)m_list.size() && m_list.at(m_pos)->isErased())
            ++m_pos;
    }
    const std::vector<RecT*>& m_list;
    int m_pos;
    bool m_skipDeleted;
};

//! Generic symbol table, ObjectARX style. Records are owned by the database.
template <class RecT>
class ArxTable : public AcDbObject {
public:
    //! Finds a record by name and opens it.
    Acad::ErrorStatus getAt(const char* name, RecT*& rec, AcDb::OpenMode mode = AcDb::kForRead) {
        rec = 0;
        if (!name)
            return Acad::eInvalidInput;
        for (size_t i = 0; i < m_entries.size(); ++i) {
            RecT* e = m_entries.at(i);
            if (!e->isErased() && std::strcmp(e->name(), name) == 0) {
                Acad::ErrorStatus es = e->open(mode);
                if (es != Acad::eOk)
                    return es;
                rec = e;
                return Acad::eOk;
            }
        }
        return Acad::eKeyNotFound;
    }
    bool has(const char* name) const {
        if (!name)
            return false;
        for (size_t i = 0; i < m_entries.size(); ++i) {
            RecT* e = m_entries.at(i);
            if (!e->isErased() && std::strcmp(e->name(), name) == 0)
                return true;
        }
        return false;
    }
    //! Adds a record to the table. The record must be unowned; the database
    //! takes ownership and assigns it a handle.
    Acad::ErrorStatus add(RecT* rec) {
        if (!rec)
            return Acad::eInvalidInput;
        if (rec->database() != 0 && rec->database() != database())
            return Acad::eWrongDatabase;
        if (rec->database() == database() && rec->database() != 0) {
            // already adopted (e.g. re-added); just append
            m_entries.push_back(rec);
            return Acad::eOk;
        }
        Acad::ErrorStatus es = arxAdoptRecord(database(), rec);
        if (es != Acad::eOk)
            return es;
        m_entries.push_back(rec);
        return Acad::eOk;
    }
    //! Erases a record by name (requires the table open kForWrite).
    Acad::ErrorStatus remove(const char* name) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        RecT* rec = 0;
        Acad::ErrorStatus es = getAt(name, rec, AcDb::kForWrite);
        if (es != Acad::eOk)
            return es;
        rec->erase();
        rec->close();
        return Acad::eOk;
    }
    int numEntries() const {
        int n = 0;
        for (size_t i = 0; i < m_entries.size(); ++i)
            if (!m_entries.at(i)->isErased())
                ++n;
        return n;
    }
    Acad::ErrorStatus newIterator(ArxTableIterator<RecT>*& pIter, bool atBeginning = true,
                                  bool skipDeleted = true) {
        pIter = new ArxTableIterator<RecT>(m_entries, atBeginning, skipDeleted);
        return Acad::eOk;
    }

    //! Low-level access to the record list (used by the reader/writer).
    std::vector<RecT*>& entries() { return m_entries; }

private:
    std::vector<RecT*> m_entries;
};

//! Symbol table record: LAYER.
class AcDbLayerTableRecord : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbLayerTableRecord, AcDbObject)
    AcDbLayerTableRecord() { m_data.reset(); }
    explicit AcDbLayerTableRecord(const DRW_Layer& data) : m_data(data) {}

    const char* name() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setName(const char* n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = n ? n : "";
        return Acad::eOk;
    }
    //! Raw DXF color (negative = layer off).
    int colorIndex() const { return m_data.color; }
    Acad::ErrorStatus setColorIndex(int c) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.color = c;
        return Acad::eOk;
    }
    bool isOff() const { return m_data.color < 0; }
    Acad::ErrorStatus setOff(bool off) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.color = off ? -std::abs(m_data.color) : std::abs(m_data.color);
        return Acad::eOk;
    }
    bool isFrozen() const { return (m_data.flags & 0x01) != 0; }
    Acad::ErrorStatus setFrozen(bool frozen) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        if (frozen)
            m_data.flags |= 0x01;
        else
            m_data.flags &= ~0x01;
        return Acad::eOk;
    }
    bool isLocked() const { return (m_data.flags & 0x04) != 0; }
    Acad::ErrorStatus setLocked(bool locked) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        if (locked)
            m_data.flags |= 0x04;
        else
            m_data.flags &= ~0x04;
        return Acad::eOk;
    }
    const char* lineType() const { return m_data.lineType.c_str(); }
    Acad::ErrorStatus setLineType(const char* lt) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.lineType = lt ? lt : "CONTINUOUS";
        return Acad::eOk;
    }
    enum DRW_LW_Conv::lineWidth lineweight() const { return m_data.lWeight; }
    Acad::ErrorStatus setLineweight(enum DRW_LW_Conv::lineWidth lw) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.lWeight = lw;
        return Acad::eOk;
    }
    bool plotFlag() const { return m_data.plotF; }
    Acad::ErrorStatus setPlotFlag(bool plot) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.plotF = plot;
        return Acad::eOk;
    }
    int trueColor() const { return m_data.color24; }
    Acad::ErrorStatus setTrueColor(int rgb) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.color24 = rgb;
        return Acad::eOk;
    }
    DRW_Layer* drwData() { return &m_data; }

private:
    DRW_Layer m_data;
};

//! Symbol table record: TEXT STYLE.
class AcDbTextStyleTableRecord : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbTextStyleTableRecord, AcDbObject)
    AcDbTextStyleTableRecord() { m_data.reset(); }
    explicit AcDbTextStyleTableRecord(const DRW_Textstyle& data) : m_data(data) {}

    const char* name() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setName(const char* n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = n ? n : "";
        return Acad::eOk;
    }
    const char* fileName() const { return m_data.font.c_str(); }
    Acad::ErrorStatus setFileName(const char* f) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.font = f ? f : "";
        return Acad::eOk;
    }
    const char* bigFontFileName() const { return m_data.bigFont.c_str(); }
    Acad::ErrorStatus setBigFontFileName(const char* f) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.bigFont = f ? f : "";
        return Acad::eOk;
    }
    double textSize() const { return m_data.height; }
    Acad::ErrorStatus setTextSize(double h) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.height = h;
        return Acad::eOk;
    }
    double xScale() const { return m_data.width; }
    Acad::ErrorStatus setXScale(double w) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.width = w;
        return Acad::eOk;
    }
    double obliqueAngle() const { return m_data.oblique / ARAD; }
    Acad::ErrorStatus setObliqueAngle(double a) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.oblique = a * ARAD;
        return Acad::eOk;
    }
    DRW_Textstyle* drwData() { return &m_data; }

private:
    DRW_Textstyle m_data;
};

//! Symbol table record: DIMENSION STYLE.
class AcDbDimStyleTableRecord : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbDimStyleTableRecord, AcDbObject)
    AcDbDimStyleTableRecord() { m_data.reset(); }
    explicit AcDbDimStyleTableRecord(const DRW_Dimstyle& data) : m_data(data) {}

    const char* name() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setName(const char* n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = n ? n : "";
        return Acad::eOk;
    }
    //! Full DRW dimstyle passthrough (low-level access).
    DRW_Dimstyle* drwData() { return &m_data; }

private:
    DRW_Dimstyle m_data;
};

//! Symbol table record: LINETYPE.
class AcDbLinetypeTableRecord : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbLinetypeTableRecord, AcDbObject)
    AcDbLinetypeTableRecord() { m_data.reset(); }
    explicit AcDbLinetypeTableRecord(const DRW_LType& data) : m_data(data) {}

    const char* name() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setName(const char* n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = n ? n : "";
        return Acad::eOk;
    }
    const char* comments() const { return m_data.desc.c_str(); }
    Acad::ErrorStatus setComments(const char* c) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.desc = c ? c : "";
        return Acad::eOk;
    }
    unsigned int numDashes() const { return (unsigned int)m_data.path.size(); }
    double dashLengthAt(unsigned int i) const { return m_data.path.at(i); }
    Acad::ErrorStatus setDashLengthAt(unsigned int i, double len) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.path.at(i) = len;
        return Acad::eOk;
    }
    Acad::ErrorStatus addDash(double len) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.path.push_back(len);
        m_data.size = (int)m_data.path.size();
        return Acad::eOk;
    }
    double patternLength() const { return m_data.length; }
    Acad::ErrorStatus setPatternLength(double l) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.length = l;
        return Acad::eOk;
    }
    DRW_LType* drwData() { return &m_data; }

private:
    DRW_LType m_data;
};

//! Symbol table record: VPORT.
class AcDbViewportTableRecord : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbViewportTableRecord, AcDbObject)
    AcDbViewportTableRecord() { m_data.reset(); }
    explicit AcDbViewportTableRecord(const DRW_Vport& data) : m_data(data) {}

    const char* name() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setName(const char* n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = n ? n : "";
        return Acad::eOk;
    }
    AcGePoint2d lowerLeftCorner() const { return AcGePoint2d(m_data.lowerLeft.x, m_data.lowerLeft.y); }
    Acad::ErrorStatus setLowerLeftCorner(const AcGePoint2d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.lowerLeft.x = p.x;
        m_data.lowerLeft.y = p.y;
        return Acad::eOk;
    }
    AcGePoint2d upperRightCorner() const { return AcGePoint2d(m_data.UpperRight.x, m_data.UpperRight.y); }
    Acad::ErrorStatus setUpperRightCorner(const AcGePoint2d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.UpperRight.x = p.x;
        m_data.UpperRight.y = p.y;
        return Acad::eOk;
    }
    double viewHeight() const { return m_data.height; }
    Acad::ErrorStatus setViewHeight(double h) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.height = h;
        return Acad::eOk;
    }
    double aspectRatio() const { return m_data.ratio; }
    Acad::ErrorStatus setAspectRatio(double r) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.ratio = r;
        return Acad::eOk;
    }
    DRW_Vport* drwData() { return &m_data; }

private:
    DRW_Vport m_data;
};

//! Symbol table record: registered application (APPID).
class AcDbRegAppTableRecord : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbRegAppTableRecord, AcDbObject)
    AcDbRegAppTableRecord() { m_data.reset(); }
    explicit AcDbRegAppTableRecord(const DRW_AppId& data) : m_data(data) {}

    const char* name() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setName(const char* n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = n ? n : "";
        return Acad::eOk;
    }
    DRW_AppId* drwData() { return &m_data; }

private:
    DRW_AppId m_data;
};

//! Block definition (BLOCK_RECORD + its entity list).
class AcDbBlockTableRecord : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbBlockTableRecord, AcDbObject)
    AcDbBlockTableRecord() { /* DRW_Block defaults */ }
    explicit AcDbBlockTableRecord(const char* name) {
        m_data.name = name ? name : "";
    }

    const char* name() const { return m_data.name.c_str(); }
    Acad::ErrorStatus setName(const char* n) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.name = n ? n : "";
        return Acad::eOk;
    }
    AcGePoint3d basePoint() const { return P3(m_data.basePoint); }
    Acad::ErrorStatus setBasePoint(const AcGePoint3d& p) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        m_data.basePoint = DRW_Coord(p.x, p.y, p.z);
        return Acad::eOk;
    }
    bool isAnonymous() const { return (m_data.flags & 0x01) != 0; }
    Acad::ErrorStatus setAnonymous(bool anon) {
        ARX_RET_IF_ERR(assertWriteEnabled());
        if (anon)
            m_data.flags |= 0x01;
        else
            m_data.flags &= ~0x01;
        return Acad::eOk;
    }

    //! Adds an entity to this block definition. Unowned entities are adopted
    //! by the database; already-adopted ones are moved into this block.
    Acad::ErrorStatus appendAcDbEntity(AcDbEntity* ent);
    int numEntities() const { return (int)m_entities.size(); }
    //! Creates an ObjectARX-style entity iterator; caller deletes it.
    Acad::ErrorStatus newIterator(AcDbBlockTableRecordIterator*& pIter, bool atBeginning = true,
                                  bool skipDeleted = true);

    //! Low-level access to the entity list (used by the reader/writer).
    std::vector<AcDbEntity*>& entities() { return m_entities; }
    DRW_Block* drwData() { return &m_data; }

private:
    DRW_Block m_data;
    std::vector<AcDbEntity*> m_entities;
};

//! Iterator over the entities of a block definition, ObjectARX style.
class AcDbBlockTableRecordIterator {
public:
    AcDbBlockTableRecordIterator(const std::vector<AcDbEntity*>& list, bool atBeginning,
                                 bool skipDeleted)
        : m_list(list), m_skipDeleted(skipDeleted) {
        m_pos = atBeginning ? 0 : (int)list.size();
        skipErased();
    }

    bool done() const { return m_pos >= (int)m_list.size(); }

    Acad::ErrorStatus step() {
        if (done())
            return Acad::eInvalidInput;
        ++m_pos;
        skipErased();
        return Acad::eOk;
    }

    Acad::ErrorStatus getEntity(AcDbEntity*& ent, AcDb::OpenMode mode = AcDb::kForRead) {
        if (done())
            return Acad::eInvalidInput;
        ent = 0;
        Acad::ErrorStatus es = m_list.at(m_pos)->open(mode);
        if (es != Acad::eOk)
            return es;
        ent = m_list.at(m_pos);
        return Acad::eOk;
    }

    Acad::ErrorStatus getEntityId(AcDbObjectId& id) const {
        if (done())
            return Acad::eInvalidInput;
        id = m_list.at(m_pos)->objectId();
        return Acad::eOk;
    }

private:
    void skipErased() {
        if (!m_skipDeleted)
            return;
        while (m_pos < (int)m_list.size() && m_list.at(m_pos)->isErased())
            ++m_pos;
    }
    const std::vector<AcDbEntity*>& m_list;
    int m_pos;
    bool m_skipDeleted;
};

inline Acad::ErrorStatus AcDbBlockTableRecord::newIterator(AcDbBlockTableRecordIterator*& pIter,
                                                           bool atBeginning, bool skipDeleted) {
    pIter = new AcDbBlockTableRecordIterator(m_entities, atBeginning, skipDeleted);
    return Acad::eOk;
}

// concrete tables (one per symbol table type)
class AcDbBlockTable : public ArxTable<AcDbBlockTableRecord> {
public:
    ARX_DECLARE_CLASS(AcDbBlockTable, AcDbObject)
};
class AcDbLayerTable : public ArxTable<AcDbLayerTableRecord> {
public:
    ARX_DECLARE_CLASS(AcDbLayerTable, AcDbObject)
};
class AcDbTextStyleTable : public ArxTable<AcDbTextStyleTableRecord> {
public:
    ARX_DECLARE_CLASS(AcDbTextStyleTable, AcDbObject)
};
class AcDbDimStyleTable : public ArxTable<AcDbDimStyleTableRecord> {
public:
    ARX_DECLARE_CLASS(AcDbDimStyleTable, AcDbObject)
};
class AcDbLinetypeTable : public ArxTable<AcDbLinetypeTableRecord> {
public:
    ARX_DECLARE_CLASS(AcDbLinetypeTable, AcDbObject)
};
class AcDbViewportTable : public ArxTable<AcDbViewportTableRecord> {
public:
    ARX_DECLARE_CLASS(AcDbViewportTable, AcDbObject)
};
class AcDbRegAppTable : public ArxTable<AcDbRegAppTableRecord> {
public:
    ARX_DECLARE_CLASS(AcDbRegAppTable, AcDbObject)
};

//! Defines desc/cast/isA for a table class (put in a .cpp).
#define ARX_DEFINE_TABLE_CLASS(Cls)                                       \
    const ArxClass* Cls::desc() {                                         \
        static const ArxClass c(#Cls, AcDbObject::desc());                \
        return &c;                                                        \
    }                                                                     \
    const ArxClass* Cls::isA() const { return Cls::desc(); }              \
    Cls* Cls::cast(AcDbObject* obj) { return dynamic_cast<Cls*>(obj); }

} // namespace arx
} // namespace dxfrw

#endif // ARX_TABLES_H
