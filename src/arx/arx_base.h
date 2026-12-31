/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: base types                           **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

#ifndef ARX_BASE_H
#define ARX_BASE_H

#include "drw_base.h"

//! Basic integer types named as in ObjectARX, so ARX-style code compiles as-is.
namespace Adesk {
typedef duint16 UInt16;
typedef duint8  UInt8;
typedef duint32 UInt32;
typedef bool    Boolean;
}

namespace dxfrw {
namespace arx {

typedef duint32 AcDbHandle;

namespace AcDb {

//! Open modes, as in ObjectARX.
enum OpenMode {
    kForRead = 0,
    kForWrite = 1,
    kForNotify = 2
};

} // namespace AcDb

namespace Acad {

//! Error status codes. The common ObjectARX names are reproduced; codes that
//! have no counterpart in a single-user in-memory database are omitted.
enum ErrorStatus {
    eOk = 0,
    eInvalidInput,
    eNullObjectId,
    eKeyNotFound,
    eDuplicateKey,
    eNotOpenForRead,
    eNotOpenForWrite,
    eWasOpenForRead,
    eWasOpenForWrite,
    eErased,
    eWrongDatabase,
    eNotThatKindOfClass,
    eOutOfMemory,
    eFileNotFound,
    eFileAccessError,
    eInvalidFile
};

} // namespace Acad

//! Runtime class descriptor. desc() returns one per class; isKindOf() walks
//! the parent chain the way AcRxClass does in ObjectARX.
class AcDbObject;
class ArxClass {
public:
    ArxClass(const char* n, const ArxClass* p) : name(n), parent(p) {}
    const char* name;
    const ArxClass* parent;
};

//! Declares desc()/cast()/isA() for a class derived from AcDbObject.
#define ARX_DECLARE_CLASS(Cls, Parent)                            \
public:                                                           \
    static const ArxClass* desc();                                \
    static Cls* cast(AcDbObject* obj);                            \
    virtual const ArxClass* isA() const;

//! Defines the members declared by ARX_DECLARE_CLASS (put in a .cpp).
#define ARX_DEFINE_CLASS(Cls, Parent)                             \
    const ArxClass* Cls::desc() {                                 \
        static const ArxClass c(#Cls, Parent::desc());            \
        return &c;                                                \
    }                                                             \
    const ArxClass* Cls::isA() const { return Cls::desc(); }      \
    Cls* Cls::cast(AcDbObject* obj) { return dynamic_cast<Cls*>(obj); }

//! Database-resident object identifier. It stays valid while the object is
//! resident; it does not itself carry an open state.
class AcDbObjectId {
public:
    AcDbObjectId() : m_obj(0) {}
    bool isNull() const { return m_obj == 0; }
    bool isValid() const { return m_obj != 0; }
    bool operator==(const AcDbObjectId& other) const { return m_obj == other.m_obj; }
    bool operator!=(const AcDbObjectId& other) const { return m_obj != other.m_obj; }

    //! Low-level: the object this id references (0 when null).
    AcDbObject* objectPointer() const { return m_obj; }

private:
    friend class AcDbObject;
    friend class AcDbDatabase;
    explicit AcDbObjectId(AcDbObject* obj) : m_obj(obj) {}
    AcDbObject* m_obj;
};

} // namespace arx
} // namespace dxfrw

#endif // ARX_BASE_H
