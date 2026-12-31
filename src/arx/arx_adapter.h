/******************************************************************************
**  libDXFrw - ObjectARX-style adapter: umbrella header                      **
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
 *  ObjectARX-style adapter over libdxfrw. Applications include this header
 *  and work with the drawing through AcDbDatabase / acdbOpenObject /
 *  iterators / cast() in the usual ObjectARX way; everything lives in
 *  namespace dxfrw::arx to stay out of the way of a real ObjectARX SDK.
 *
 *  Minimal example:
 *  \code
 *  using namespace dxfrw::arx;
 *  AcDbDatabase db;
 *  if (db.readDxf("input.dxf") == Acad::eOk) {
 *      AcDbBlockTableRecord* ms = db.modelSpace();
 *      AcDbBlockTableRecordIterator* it = 0;
 *      ms->newIterator(it);
 *      for (; !it->done(); it->step()) {
 *          AcDbEntity* ent = 0;
 *          if (it->getEntity(ent, AcDb::kForRead) != Acad::eOk)
 *              continue;
 *          if (ent->isKindOf(AcDbCircle::desc()))
 *              AcDbCircle::cast(ent)->radius();
 *          ent->close();
 *      }
 *      delete it;
 *      ms->close();
 *      db.saveAs("output.dxf", DRW::AC1015, false);
 *  }
 *  \endcode
 */

#ifndef ARX_ADAPTER_H
#define ARX_ADAPTER_H

#include "arx_base.h"
#include "arx_ge.h"
#include "arx_object.h"
#include "arx_entities.h"
#include "arx_tables.h"
#include "arx_database.h"

#endif // ARX_ADAPTER_H
