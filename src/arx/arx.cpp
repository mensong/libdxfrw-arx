/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: core implementations                 **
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

#include <algorithm>
#include <cstring>

namespace dxfrw {
namespace arx {

// --- AcDbObject -----------------------------------------------------------

const ArxClass* AcDbObject::desc() {
    static const ArxClass c("AcDbObject", 0);
    return &c;
}

AcDbObject* AcDbObject::cast(AcDbObject* obj) { return dynamic_cast<AcDbObject*>(obj); }

const ArxClass* AcDbObject::isA() const { return AcDbObject::desc(); }

bool AcDbObject::isKindOf(const ArxClass* cls) const {
    for (const ArxClass* k = isA(); k; k = k->parent)
        if (k == cls)
            return true;
    return false;
}

AcDbObject::AcDbObject()
    : m_handle(DRW::NoHandle), m_db(0), m_openCount(0), m_writeOpen(false), m_erased(false),
      m_owner() {}

AcDbObject::~AcDbObject() {}

AcDbObjectId AcDbObject::objectId() const {
    return AcDbObjectId(const_cast<AcDbObject*>(this));
}

Acad::ErrorStatus AcDbObject::open(AcDb::OpenMode mode, bool openErased) {
    if (m_erased && !openErased)
        return Acad::eErased;
    if (m_openCount > 0) {
        if (m_writeOpen)
            return Acad::eWasOpenForWrite;
        if (mode == AcDb::kForWrite)
            return Acad::eWasOpenForRead;
    }
    ++m_openCount;
    if (mode == AcDb::kForWrite)
        m_writeOpen = true;
    return Acad::eOk;
}

Acad::ErrorStatus AcDbObject::close() {
    if (m_openCount == 0)
        return Acad::eNotOpenForRead;
    --m_openCount;
    if (m_openCount == 0)
        m_writeOpen = false;
    return Acad::eOk;
}

Acad::ErrorStatus AcDbObject::erase() {
    ARX_RET_IF_ERR(assertWriteEnabled());
    m_erased = true;
    return Acad::eOk;
}

Acad::ErrorStatus AcDbObject::unerase() {
    m_erased = false;
    return Acad::eOk;
}

// --- AcDbEntity common accessors ------------------------------------------

ARX_DEFINE_CLASS(AcDbEntity, AcDbObject)

const char* AcDbEntity::layer() const {
    return const_cast<AcDbEntity*>(this)->drwEntity()->layer.c_str();
}

Acad::ErrorStatus AcDbEntity::setLayer(const char* name) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    drwEntity()->layer = name ? name : "0";
    return Acad::eOk;
}

const char* AcDbEntity::lineType() const {
    return const_cast<AcDbEntity*>(this)->drwEntity()->lineType.c_str();
}

Acad::ErrorStatus AcDbEntity::setLineType(const char* name) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    drwEntity()->lineType = name ? name : "BYLAYER";
    return Acad::eOk;
}

Adesk::UInt16 AcDbEntity::colorIndex() const {
    return (Adesk::UInt16)const_cast<AcDbEntity*>(this)->drwEntity()->color;
}

Acad::ErrorStatus AcDbEntity::setColorIndex(Adesk::UInt16 index) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    drwEntity()->color = (int)index;
    return Acad::eOk;
}

int AcDbEntity::trueColor() const {
    return const_cast<AcDbEntity*>(this)->drwEntity()->color24;
}

Acad::ErrorStatus AcDbEntity::setTrueColor(int rgb) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    drwEntity()->color24 = rgb;
    return Acad::eOk;
}

enum DRW_LW_Conv::lineWidth AcDbEntity::lineweight() const {
    return const_cast<AcDbEntity*>(this)->drwEntity()->lWeight;
}

Acad::ErrorStatus AcDbEntity::setLineweight(enum DRW_LW_Conv::lineWidth lw) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    drwEntity()->lWeight = lw;
    return Acad::eOk;
}

double AcDbEntity::linetypeScale() const {
    return const_cast<AcDbEntity*>(this)->drwEntity()->ltypeScale;
}

Acad::ErrorStatus AcDbEntity::setLinetypeScale(double scale) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    if (scale <= 0.0)
        return Acad::eInvalidInput;
    drwEntity()->ltypeScale = scale;
    return Acad::eOk;
}

bool AcDbEntity::visibility() const {
    return const_cast<AcDbEntity*>(this)->drwEntity()->visible;
}

Acad::ErrorStatus AcDbEntity::setVisibility(bool visible) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    drwEntity()->visible = visible;
    return Acad::eOk;
}

DRW::Space AcDbEntity::space() const {
    return const_cast<AcDbEntity*>(this)->drwEntity()->space;
}

Acad::ErrorStatus AcDbEntity::setSpace(DRW::Space sp) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    drwEntity()->space = sp;
    return Acad::eOk;
}

// --- concrete table classes ------------------------------------------------

ARX_DEFINE_TABLE_CLASS(AcDbBlockTable)
ARX_DEFINE_TABLE_CLASS(AcDbLayerTable)
ARX_DEFINE_TABLE_CLASS(AcDbTextStyleTable)
ARX_DEFINE_TABLE_CLASS(AcDbDimStyleTable)
ARX_DEFINE_TABLE_CLASS(AcDbLinetypeTable)
ARX_DEFINE_TABLE_CLASS(AcDbViewportTable)
ARX_DEFINE_TABLE_CLASS(AcDbRegAppTable)

ARX_DEFINE_CLASS(AcDbLayerTableRecord, AcDbObject)
ARX_DEFINE_CLASS(AcDbTextStyleTableRecord, AcDbObject)
ARX_DEFINE_CLASS(AcDbDimStyleTableRecord, AcDbObject)
ARX_DEFINE_CLASS(AcDbLinetypeTableRecord, AcDbObject)
ARX_DEFINE_CLASS(AcDbViewportTableRecord, AcDbObject)
ARX_DEFINE_CLASS(AcDbRegAppTableRecord, AcDbObject)
ARX_DEFINE_CLASS(AcDbBlockTableRecord, AcDbObject)

// --- database --------------------------------------------------------------

Acad::ErrorStatus arxAdoptRecord(AcDbDatabase* db, AcDbObject* rec) {
    if (!db || !rec)
        return Acad::eInvalidInput;
    return db->adoptObject(rec);
}

AcDbDatabase::AcDbDatabase()
    : m_nextHandle(0x50), m_version(DRW::AC1015), m_blockTable(0), m_layerTable(0),
      m_textStyleTable(0), m_dimStyleTable(0), m_linetypeTable(0), m_viewportTable(0),
      m_regAppTable(0), m_modelSpace(0), m_paperSpace(0) {
    m_blockTable = new AcDbBlockTable();
    adoptObject(m_blockTable);
    m_layerTable = new AcDbLayerTable();
    adoptObject(m_layerTable);
    m_textStyleTable = new AcDbTextStyleTable();
    adoptObject(m_textStyleTable);
    m_dimStyleTable = new AcDbDimStyleTable();
    adoptObject(m_dimStyleTable);
    m_linetypeTable = new AcDbLinetypeTable();
    adoptObject(m_linetypeTable);
    m_viewportTable = new AcDbViewportTable();
    adoptObject(m_viewportTable);
    m_regAppTable = new AcDbRegAppTable();
    adoptObject(m_regAppTable);
    createDefaults();
}

AcDbDatabase::~AcDbDatabase() {
    for (size_t i = 0; i < m_objects.size(); ++i)
        delete m_objects.at(i);
}

void AcDbDatabase::createDefaults() {
    AcDbLinetypeTableRecord* lt = new AcDbLinetypeTableRecord();
    lt->setName("CONTINUOUS");
    adoptObject(lt);
    m_linetypeTable->entries().push_back(lt);

    AcDbLayerTableRecord* l0 = new AcDbLayerTableRecord();
    l0->setName("0");
    adoptObject(l0);
    m_layerTable->entries().push_back(l0);

    AcDbTextStyleTableRecord* ts = new AcDbTextStyleTableRecord();
    ts->setName("STANDARD");
    adoptObject(ts);
    m_textStyleTable->entries().push_back(ts);

    AcDbDimStyleTableRecord* ds = new AcDbDimStyleTableRecord();
    ds->setName("STANDARD");
    adoptObject(ds);
    m_dimStyleTable->entries().push_back(ds);

    AcDbRegAppTableRecord* ap = new AcDbRegAppTableRecord();
    ap->setName("ACAD");
    adoptObject(ap);
    m_regAppTable->entries().push_back(ap);

    AcDbViewportTableRecord* vp = new AcDbViewportTableRecord();
    vp->setName("*ACTIVE");
    adoptObject(vp);
    m_viewportTable->entries().push_back(vp);

    m_modelSpace = new AcDbBlockTableRecord("*Model_Space");
    adoptObject(m_modelSpace);
    m_paperSpace = new AcDbBlockTableRecord("*Paper_Space");
    adoptObject(m_paperSpace);
    m_blockTable->entries().push_back(m_modelSpace);
    m_blockTable->entries().push_back(m_paperSpace);
}

AcDbHandle AcDbDatabase::newHandle() {
    return m_nextHandle++;
}

void AcDbDatabase::attachEntity(AcDbEntity* ent, AcDbBlockTableRecord* target) {
    DRW_Entity* d = ent->drwEntity();
    if (!target)
        target = d->space == DRW::PaperSpace ? m_paperSpace : m_modelSpace;
    target->entities().push_back(ent);
    ent->m_owner = AcDbObjectId(target);
    d->parentHandle = target->handle();
}

Acad::ErrorStatus AcDbDatabase::adoptObject(AcDbObject* obj, AcDbHandle requestedHandle) {
    if (!obj)
        return Acad::eInvalidInput;
    if (obj->m_db != 0)
        return obj->m_db == this ? Acad::eOk : Acad::eWrongDatabase;
    AcDbHandle h = requestedHandle;
    if (h == DRW::NoHandle || m_byHandle.find(h) != m_byHandle.end())
        h = newHandle();
    else if (h >= m_nextHandle)
        m_nextHandle = h + 1;
    obj->m_db = this;
    obj->m_handle = h;
    m_byHandle[h] = obj;
    m_objects.push_back(obj);
    return Acad::eOk;
}

AcDbObjectId AcDbDatabase::objectIdByHandle(AcDbHandle h) const {
    std::map<AcDbHandle, AcDbObject*>::const_iterator it = m_byHandle.find(h);
    if (it == m_byHandle.end())
        return AcDbObjectId();
    return AcDbObjectId(it->second);
}

AcDbObject* AcDbDatabase::objectByHandle(AcDbHandle h) const {
    std::map<AcDbHandle, AcDbObject*>::const_iterator it = m_byHandle.find(h);
    return it == m_byHandle.end() ? 0 : it->second;
}

AcDbObjectId AcDbDatabase::blockRecordIdByName(const char* name) const {
    if (!name)
        return AcDbObjectId();
    const std::vector<AcDbBlockTableRecord*>& list = m_blockTable->entries();
    for (size_t i = 0; i < list.size(); ++i) {
        AcDbBlockTableRecord* r = list.at(i);
        if (!r->isErased() && std::strcmp(r->name(), name) == 0)
            return AcDbObjectId(r);
    }
    return AcDbObjectId();
}

#define ARX_GET_TABLE(Fn, TableCls, Member)                                          \
    Acad::ErrorStatus AcDbDatabase::Fn(TableCls*& rec, AcDb::OpenMode mode) {        \
        Acad::ErrorStatus es = Member->open(mode);                                   \
        if (es != Acad::eOk)                                                         \
            return es;                                                               \
        rec = Member;                                                                \
        return Acad::eOk;                                                            \
    }

ARX_GET_TABLE(getBlockTable, AcDbBlockTable, m_blockTable)
ARX_GET_TABLE(getLayerTable, AcDbLayerTable, m_layerTable)
ARX_GET_TABLE(getTextStyleTable, AcDbTextStyleTable, m_textStyleTable)
ARX_GET_TABLE(getDimStyleTable, AcDbDimStyleTable, m_dimStyleTable)
ARX_GET_TABLE(getLinetypeTable, AcDbLinetypeTable, m_linetypeTable)
ARX_GET_TABLE(getViewportTable, AcDbViewportTable, m_viewportTable)
ARX_GET_TABLE(getRegAppTable, AcDbRegAppTable, m_regAppTable)

Acad::ErrorStatus AcDbDatabase::openModelSpace(AcDbBlockTableRecord*& rec, AcDb::OpenMode mode) {
    Acad::ErrorStatus es = m_modelSpace->open(mode);
    if (es != Acad::eOk)
        return es;
    rec = m_modelSpace;
    return Acad::eOk;
}

Acad::ErrorStatus AcDbDatabase::openPaperSpace(AcDbBlockTableRecord*& rec, AcDb::OpenMode mode) {
    Acad::ErrorStatus es = m_paperSpace->open(mode);
    if (es != Acad::eOk)
        return es;
    rec = m_paperSpace;
    return Acad::eOk;
}

AcDbBlockTableRecord* AcDbDatabase::modelSpace() {
    AcDbBlockTableRecord* rec = 0;
    openModelSpace(rec, AcDb::kForRead);
    return rec;
}

AcDbBlockTableRecord* AcDbDatabase::paperSpace() {
    AcDbBlockTableRecord* rec = 0;
    openPaperSpace(rec, AcDb::kForRead);
    return rec;
}

Acad::ErrorStatus AcDbDatabase::openBlockTableRecord(const char* name, AcDbBlockTableRecord*& rec,
                                                     AcDb::OpenMode mode) {
    rec = 0;
    if (!name)
        return Acad::eInvalidInput;
    const std::vector<AcDbBlockTableRecord*>& list = m_blockTable->entries();
    for (size_t i = 0; i < list.size(); ++i) {
        AcDbBlockTableRecord* r = list.at(i);
        if (!r->isErased() && std::strcmp(r->name(), name) == 0) {
            Acad::ErrorStatus es = r->open(mode);
            if (es != Acad::eOk)
                return es;
            rec = r;
            return Acad::eOk;
        }
    }
    return Acad::eKeyNotFound;
}

Acad::ErrorStatus AcDbDatabase::appendEntityToBlock(AcDbBlockTableRecord* rec, AcDbEntity* ent) {
    if (!rec || !ent)
        return Acad::eInvalidInput;
    if (rec->database() != this)
        return Acad::eWrongDatabase;
    if (ent->database() == 0) {
        Acad::ErrorStatus es = adoptObject(ent);
        if (es != Acad::eOk)
            return es;
    } else if (ent->database() != this) {
        return Acad::eWrongDatabase;
    } else {
        // already resident: detach from the previous owner block, if any
        AcDbObject* old = ent->ownerId().objectPointer();
        AcDbBlockTableRecord* oldRec = dynamic_cast<AcDbBlockTableRecord*>(old);
        if (oldRec && oldRec != rec) {
            std::vector<AcDbEntity*>& list = oldRec->entities();
            list.erase(std::remove(list.begin(), list.end(), ent), list.end());
        }
    }
    rec->entities().push_back(ent);
    ent->m_owner = AcDbObjectId(rec);
    ent->drwEntity()->space = rec == m_paperSpace ? DRW::PaperSpace : DRW::ModelSpace;
    ent->drwEntity()->parentHandle = rec->handle();
    return Acad::eOk;
}

Acad::ErrorStatus AcDbBlockTableRecord::appendAcDbEntity(AcDbEntity* ent) {
    ARX_RET_IF_ERR(assertWriteEnabled());
    if (!ent)
        return Acad::eInvalidInput;
    AcDbDatabase* db = database();
    if (!db)
        return Acad::eInvalidInput;
    return db->appendEntityToBlock(this, ent);
}

} // namespace arx
} // namespace dxfrw
