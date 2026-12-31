/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: object/entity base classes           **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

#ifndef ARX_OBJECT_H
#define ARX_OBJECT_H

#include <string>
#include "arx_base.h"
#include "arx_ge.h"
#include "drw_entities.h"
#include "drw_objects.h"

class dxfRW;

namespace dxfrw {
namespace arx {

class AcDbDatabase;

//! Base class of every database-resident adapter object.
/*!
 *  Objects are permanently resident in their AcDbDatabase; open/close only
 *  guards access. Changes made while open kForWrite take effect immediately,
 *  so close() releases the open state rather than committing pending data.
 */
class AcDbObject {
public:
    static const ArxClass* desc();
    static AcDbObject* cast(AcDbObject* obj);
    virtual const ArxClass* isA() const;
    bool isKindOf(const ArxClass* cls) const;

    AcDbObject();
    virtual ~AcDbObject();

private:
    AcDbObject(const AcDbObject&);            // non-copyable
    AcDbObject& operator=(const AcDbObject&);

public:
    AcDbObjectId objectId() const;
    AcDbHandle handle() const { return m_handle; }
    AcDbDatabase* database() const { return m_db; }

    //! Open the object for the requested mode. Applications should use
    //! acdbOpenObject() / the table getAt() helpers instead of calling this.
    Acad::ErrorStatus open(AcDb::OpenMode mode, bool openErased = false);
    //! Release one open state acquired by open().
    Acad::ErrorStatus close();
    //! Soft-delete the object; requires being open kForWrite. Erased objects
    //! are skipped by iterators and not written on save.
    Acad::ErrorStatus erase();
    Acad::ErrorStatus unerase();
    bool isErased() const { return m_erased; }

    //! Id of the object owning this one (for entities: their block record).
    AcDbObjectId ownerId() const { return m_owner; }

protected:
    //! Setters call this; returns eNotOpenForWrite unless the object is
    //! currently open kForWrite, mirroring ObjectARX write protection.
    Acad::ErrorStatus assertWriteEnabled() const {
        if (m_openCount == 0)
            return Acad::eNotOpenForWrite;
        if (!m_writeOpen)
            return Acad::eNotOpenForWrite;
        return Acad::eOk;
    }

private:
    friend class AcDbDatabase;
    AcDbHandle m_handle;
    AcDbDatabase* m_db;
    int m_openCount;
    bool m_writeOpen;
    bool m_erased;
    AcDbObjectId m_owner;
};

//! Base class of all drawing entities (lines, circles, inserts, ...).
/*!
 *  Each concrete wrapper keeps its DRW_ value object; drwEntity() exposes it
 *  so that the common accessors below and the DXF writer can reach the data
 *  without virtual per-field plumbing.
 */
class AcDbEntity : public AcDbObject {
public:
    ARX_DECLARE_CLASS(AcDbEntity, AcDbObject)

    const char* layer() const;
    Acad::ErrorStatus setLayer(const char* name);
    const char* lineType() const;
    Acad::ErrorStatus setLineType(const char* name);
    Adesk::UInt16 colorIndex() const;
    Acad::ErrorStatus setColorIndex(Adesk::UInt16 index);
    int trueColor() const;                       //!< 24-bit RGB color, -1 when not set
    Acad::ErrorStatus setTrueColor(int rgb);
    enum DRW_LW_Conv::lineWidth lineweight() const;
    Acad::ErrorStatus setLineweight(enum DRW_LW_Conv::lineWidth lw);
    double linetypeScale() const;
    Acad::ErrorStatus setLinetypeScale(double scale);
    bool visibility() const;
    Acad::ErrorStatus setVisibility(bool visible);
    //! Model or paper space of the entity.
    DRW::Space space() const;
    Acad::ErrorStatus setSpace(DRW::Space sp);

    //! Write this entity's DXF form through dxfRW (used on save).
    virtual Acad::ErrorStatus writeTo(dxfRW* writer) = 0;
    //! Underlying DRW value object (low-level access).
    virtual DRW_Entity* drwEntity() = 0;
};

//! Converts an error expression into an early return from a setter.
#define ARX_RET_IF_ERR(expr)                                          \
    do {                                                              \
        Acad::ErrorStatus _arx_es = (expr);                           \
        if (_arx_es != Acad::eOk) return _arx_es;                     \
    } while (0)

} // namespace arx
} // namespace dxfrw

#endif // ARX_OBJECT_H
