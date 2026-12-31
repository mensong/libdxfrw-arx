/******************************************************************************
**  libDXFrw - ObjectARX-style adapter tests                                 **
**                                                                           **
**  Copyright (C) 2025 libdxfrw contributors                                **
**                                                                           **
**  This library is free software, licensed under the terms of the GNU       **
**  General Public License as published by the Free Software Foundation,     **
**  either version 2 of the License, or (at your option) any later version.  **
**  You should have received a copy of the GNU General Public License        **
**  along with this program.  If not, see <http://www.gnu.org/licenses/>.    **
******************************************************************************/

#include "arx/arx_adapter.h"
#include <cstdio>
#include <cmath>
#include <cstring>
#include <iostream>
#include <string>

using namespace dxfrw::arx;

static bool feq(double a, double b) { return std::fabs(a - b) < 1e-9; }

static int g_nestedRefs = 0;

//! Recursive traversal skeleton, exactly the ObjectARX shape it must support.
static void traverseBlock(AcDbBlockTableRecord* pBtr, int depth = 0) {
    AcDbBlockTableRecordIterator* pIter = 0;
    pBtr->newIterator(pIter, true, true);

    for (; !pIter->done(); pIter->step()) {
        AcDbEntity* pEntity = 0;
        if (pIter->getEntity(pEntity, AcDb::kForRead) != Acad::eOk)
            continue;

        if (pEntity->isKindOf(AcDbBlockReference::desc())) {
            AcDbBlockReference* pRef = AcDbBlockReference::cast(pEntity);
            AcDbObjectId blockDefId = pRef->blockTableRecord();
            AcDbBlockTableRecord* pBlockDef = 0;
            if (acdbOpenObject(pBlockDef, blockDefId, AcDb::kForRead) == Acad::eOk) {
                if (depth == 0)
                    g_nestedRefs++;
                traverseBlock(pBlockDef, depth + 1);
                pBlockDef->close();
            }
        }

        pEntity->close();
    }

    delete pIter;
}

//! ObjectARX-style modify-by-id helper.
static Acad::ErrorStatus changeColor(AcDbObjectId entId, Adesk::UInt16 newColor) {
    AcDbEntity* pEntity = 0;
    if (acdbOpenObject(pEntity, entId, AcDb::kForWrite) != Acad::eOk)
        return Acad::eInvalidInput;
    pEntity->setColorIndex(newColor);
    pEntity->close();
    return Acad::eOk;
}

//! Creates a drawing: two entities in model space, one nested block inserted.
static Acad::ErrorStatus buildDrawing(AcDbDatabase& db) {
    AcDbBlockTableRecord* ms = 0;
    Acad::ErrorStatus es = db.openModelSpace(ms, AcDb::kForWrite);
    if (es != Acad::eOk)
        return es;

    AcDbCircle* circle = new AcDbCircle(AcGePoint3d(0, 0, 0), AcGeVector3d(0, 0, 1), 50.0);
    circle->setColorIndex(1);
    es = ms->appendAcDbEntity(circle);
    circle->close();
    if (es != Acad::eOk)
        return es;

    AcDbText* text = new AcDbText(AcGePoint3d(10, 20, 0), "hello arx", 3.5);
    es = ms->appendAcDbEntity(text);
    text->close();
    if (es != Acad::eOk)
        return es;

    // a block definition containing one line
    AcDbBlockTable* bt = 0;
    es = db.getBlockTable(bt, AcDb::kForWrite);
    if (es != Acad::eOk)
        return es;
    AcDbBlockTableRecord* btr = new AcDbBlockTableRecord("MYBLOCK");
    es = bt->add(btr);
    bt->close();
    if (es != Acad::eOk)
        return es;
    es = btr->open(AcDb::kForWrite);
    if (es != Acad::eOk)
        return es;
    AcDbLine* bl = new AcDbLine(AcGePoint3d(0, 0, 0), AcGePoint3d(10, 10, 0));
    es = btr->appendAcDbEntity(bl);
    bl->close();
    btr->close();
    if (es != Acad::eOk)
        return es;

    // insert it into model space
    AcDbBlockReference* ref = new AcDbBlockReference(AcGePoint3d(100, 50, 0), "MYBLOCK");
    es = ms->appendAcDbEntity(ref);
    ref->close();
    ms->close();
    return es;
}

static bool testCreateSaveReload() {
    std::cout << "\n=== Test: Create / Save / Reload ===" << std::endl;

    const char* file1 = "test_arx_1.dxf";
    const char* file2 = "test_arx_2.dxf";

    {
        AcDbDatabase db;
        Acad::ErrorStatus es = buildDrawing(db);
        if (es != Acad::eOk) {
            std::cout << "- build failed: " << es << std::endl;
            return false;
        }
        es = db.saveAs(file1, DRW::AC1015, false);
        if (es != Acad::eOk) {
            std::cout << "- save failed: " << es << std::endl;
            return false;
        }
    }

    AcDbDatabase db2;
    if (db2.readDxf(file1) != Acad::eOk) {
        std::cout << "- reload failed" << std::endl;
        return false;
    }

    // model space must contain circle + text + insert
    AcDbBlockTableRecord* ms = db2.modelSpace();
    AcDbBlockTableRecordIterator* it = 0;
    ms->newIterator(it);
    int circles = 0, texts = 0, inserts = 0, lines = 0, others = 0;
    double radius = 0.0;
    AcDbObjectId circleId;
    for (; !it->done(); it->step()) {
        AcDbEntity* ent = 0;
        if (it->getEntity(ent, AcDb::kForRead) != Acad::eOk)
            continue;
        if (AcDbCircle::cast(ent)) {
            circles++;
            radius = AcDbCircle::cast(ent)->radius();
            circleId = ent->objectId();
        } else if (AcDbText::cast(ent))
            texts++;
        else if (AcDbBlockReference::cast(ent))
            inserts++;
        else if (AcDbLine::cast(ent))
            lines++;
        else
            others++;
        ent->close();
    }
    delete it;
    ms->close();

    if (circles != 1 || texts != 1 || inserts != 1 || lines != 0 || others != 0) {
        std::cout << "- wrong entity mix: circle=" << circles << " text=" << texts
                  << " insert=" << inserts << " line=" << lines << " other=" << others << std::endl;
        return false;
    }
    if (!feq(radius, 50.0)) {
        std::cout << "- circle radius wrong: " << radius << std::endl;
        return false;
    }

    // insert must resolve to the block definition, and the recursion must
    // reach the line inside it
    g_nestedRefs = 0;
    ms = db2.modelSpace();
    traverseBlock(ms);
    ms->close();
    if (g_nestedRefs != 1) {
        std::cout << "- nested block not reached: " << g_nestedRefs << std::endl;
        return false;
    }

    // block definition contents
    AcDbBlockTableRecord* btr = 0;
    if (db2.openBlockTableRecord("MYBLOCK", btr) != Acad::eOk) {
        std::cout << "- MYBLOCK not found" << std::endl;
        return false;
    }
    btr->newIterator(it);
    int blockLines = 0;
    for (; !it->done(); it->step()) {
        AcDbEntity* ent = 0;
        if (it->getEntity(ent, AcDb::kForRead) != Acad::eOk)
            continue;
        if (AcDbLine::cast(ent))
            blockLines++;
        ent->close();
    }
    delete it;
    btr->close();
    if (blockLines != 1) {
        std::cout << "- MYBLOCK contents wrong: " << blockLines << std::endl;
        return false;
    }

    // modify by id (ObjectARX changeColor pattern), then round-trip again
    if (changeColor(circleId, 3) != Acad::eOk) {
        std::cout << "- changeColor failed" << std::endl;
        return false;
    }
    if (db2.saveAs(file2, DRW::AC1018, false) != Acad::eOk) {
        std::cout << "- second save failed" << std::endl;
        return false;
    }

    AcDbDatabase db3;
    if (db3.readDxf(file2) != Acad::eOk) {
        std::cout << "- second reload failed" << std::endl;
        return false;
    }
    bool ok = false;
    ms = db3.modelSpace();
    ms->newIterator(it);
    for (; !it->done(); it->step()) {
        AcDbEntity* ent = 0;
        if (it->getEntity(ent, AcDb::kForRead) != Acad::eOk)
            continue;
        AcDbCircle* c = AcDbCircle::cast(ent);
        if (c)
            ok = c->colorIndex() == 3 && feq(c->radius(), 50.0);
        ent->close();
    }
    delete it;
    ms->close();

    std::remove(file1);
    std::remove(file2);
    if (!ok)
        std::cout << "- color/radius lost on round trip" << std::endl;
    return ok;
}

static bool testOpenCloseSemantics() {
    std::cout << "\n=== Test: Open/Close Semantics ===" << std::endl;

    AcDbCircle c;
    // closing something never opened must fail
    if (c.close() == Acad::eOk) {
        std::cout << "- close without open succeeded" << std::endl;
        return false;
    }
    // a second write-open must fail while the object is open for write
    if (c.open(AcDb::kForWrite) != Acad::eOk) {
        std::cout << "- first open failed" << std::endl;
        return false;
    }
    if (c.open(AcDb::kForWrite) != Acad::eWasOpenForWrite) {
        std::cout << "- second write open did not fail" << std::endl;
        return false;
    }
    if (c.open(AcDb::kForRead) != Acad::eWasOpenForWrite) {
        std::cout << "- read open during write open did not fail" << std::endl;
        return false;
    }
    // setters require a write open
    if (c.setRadius(12.0) != Acad::eOk) {
        std::cout << "- setter refused while open for write" << std::endl;
        return false;
    }
    c.close();
    if (c.setRadius(12.0) != Acad::eNotOpenForWrite) {
        std::cout << "- setter accepted without write open" << std::endl;
        return false;
    }
    if (!feq(c.radius(), 12.0)) {
        std::cout << "- change lost on close" << std::endl;
        return false;
    }
    // two read-opens are fine; a write-open between them is not
    if (c.open(AcDb::kForRead) != Acad::eOk || c.open(AcDb::kForRead) != Acad::eOk) {
        std::cout << "- double read open failed" << std::endl;
        return false;
    }
    if (c.open(AcDb::kForWrite) != Acad::eWasOpenForRead) {
        std::cout << "- write open during read open did not fail" << std::endl;
        return false;
    }
    c.close();
    c.close();
    if (c.radius() != 12.0) {
        std::cout << "- radius getter wrong" << std::endl;
        return false;
    }
    return true;
}

static bool testCastAndIsKindOf() {
    std::cout << "\n=== Test: cast/isKindOf ===" << std::endl;

    AcDbDatabase db;
    if (buildDrawing(db) != Acad::eOk)
        return false;

    AcDbBlockTableRecord* ms = db.modelSpace();
    AcDbBlockTableRecordIterator* it = 0;
    ms->newIterator(it);
    bool sawCircleCast = false, sawNullCast = false, sawKindOf = false, sawNegativeKindOf = false;
    for (; !it->done(); it->step()) {
        AcDbEntity* ent = 0;
        if (it->getEntity(ent, AcDb::kForRead) != Acad::eOk)
            continue;
        AcDbCircle* c = AcDbCircle::cast(ent);
        if (c) {
            sawCircleCast = true;
            if (feq(c->radius(), 50.0))
                sawKindOf = ent->isKindOf(AcDbCircle::desc());
            if (c->cast(ent) == c)
                sawNullCast = true; // trivially self
        } else if (AcDbText::cast(ent)) {
            // a text is not a circle: cast must fail, isKindOf must say no
            if (AcDbCircle::cast(ent) == 0)
                sawNullCast = true;
            if (!ent->isKindOf(AcDbCircle::desc()))
                sawNegativeKindOf = true;
        }
        ent->close();
    }
    delete it;
    ms->close();

    if (!sawCircleCast || !sawNullCast || !sawKindOf || !sawNegativeKindOf) {
        std::cout << "- cast=" << sawCircleCast << " null=" << sawNullCast << " kindOf="
                  << sawKindOf << " neg=" << sawNegativeKindOf << std::endl;
        return false;
    }
    return true;
}

static bool testErase() {
    std::cout << "\n=== Test: Erase ===" << std::endl;

    const char* file = "test_arx_erase.dxf";
    AcDbObjectId lineId;
    {
        AcDbDatabase db;
        if (buildDrawing(db) != Acad::eOk)
            return false;
        // find the text and erase it
        AcDbBlockTableRecord* ms = db.modelSpace();
        AcDbBlockTableRecordIterator* it = 0;
        ms->newIterator(it);
        for (; !it->done(); it->step()) {
            AcDbEntity* ent = 0;
            if (it->getEntity(ent, AcDb::kForWrite) != Acad::eOk)
                continue;
            if (AcDbText::cast(ent)) {
                ent->erase();
            } else if (AcDbCircle::cast(ent)) {
                lineId = ent->objectId();
            }
            ent->close();
        }
        delete it;
        ms->close();

        // iterator must skip the erased one
        ms = db.modelSpace();
        ms->newIterator(it);
        int count = 0;
        for (; !it->done(); it->step())
            count++;
        delete it;
        ms->close();
        if (count != 2) {
            std::cout << "- iterator did not skip erased entity: " << count << std::endl;
            return false;
        }
        if (db.saveAs(file, DRW::AC1015, false) != Acad::eOk)
            return false;
    }

    AcDbDatabase db2;
    if (db2.readDxf(file) != Acad::eOk)
        return false;
    AcDbBlockTableRecord* ms = db2.modelSpace();
    AcDbBlockTableRecordIterator* it = 0;
    ms->newIterator(it);
    int count = 0, texts = 0;
    for (; !it->done(); it->step()) {
        AcDbEntity* ent = 0;
        if (it->getEntity(ent, AcDb::kForRead) != Acad::eOk)
            continue;
        if (AcDbText::cast(ent))
            texts++;
        count++;
        ent->close();
    }
    delete it;
    ms->close();
    std::remove(file);
    if (count != 2 || texts != 0) {
        std::cout << "- erased entity came back: count=" << count << " texts=" << texts << std::endl;
        return false;
    }
    (void)lineId;
    return true;
}

static bool testAllEntityTypes() {
    std::cout << "\n=== Test: All Entity Types Round Trip ===" << std::endl;

    const char* file = "test_arx_types.dxf";
    {
        AcDbDatabase db;
        AcDbBlockTableRecord* ms = 0;
        if (db.openModelSpace(ms, AcDb::kForWrite) != Acad::eOk)
            return false;

        AcDbEntity* ents[] = {
            new AcDbPoint(AcGePoint3d(1, 2, 0)),
            new AcDbLine(AcGePoint3d(0, 0, 0), AcGePoint3d(5, 5, 0)),
            new AcDbCircle(AcGePoint3d(1, 1, 0), AcGeVector3d(0, 0, 1), 4.0),
            new AcDbArc(AcGePoint3d(2, 2, 0), 3.0, 0.2, 1.2),
            new AcDbEllipse(),
            new AcDbTrace(),
            new AcDbSolid(),
            new AcDbFace(),
            new AcDbRay(),
            new AcDbXline(),
            new AcDbPolyline(),
            new AcDb2dPolyline(),
            new AcDbSpline(),
            new AcDbText(AcGePoint3d(3, 3, 0), "text", 2.0),
            new AcDbMText(),
            new AcDbHatch(),
            new AcDbLeader(),
            new AcDbViewport(),
            new AcDbAlignedDimension(),
            new AcDbRotatedDimension(),
            new AcDbRadialDimension(),
            new AcDbDiametricDimension(),
            new AcDb2LineAngularDimension(),
            new AcDb3PointAngularDimension(),
            new AcDbOrdinateDimension()
        };
        const int count = (int)(sizeof(ents) / sizeof(ents[0]));

        // fill in the ones that need content (entities open kForWrite first)
        AcDbEllipse* el = AcDbEllipse::cast(ents[4]);
        el->open(AcDb::kForWrite);
        el->setCenter(AcGePoint3d(1, 1, 0));
        el->setMajorAxis(AcGeVector3d(5, 0, 0));
        el->setRadiusRatio(0.5);
        el->close();
        AcDbPolyline* lwp = AcDbPolyline::cast(ents[10]);
        lwp->open(AcDb::kForWrite);
        lwp->addVertexAt(AcGePoint2d(0, 0));
        lwp->addVertexAt(AcGePoint2d(10, 0), 0.5);
        lwp->addVertexAt(AcGePoint2d(10, 10));
        lwp->close();
        AcDb2dPolyline* p2 = AcDb2dPolyline::cast(ents[11]);
        p2->open(AcDb::kForWrite);
        p2->addVertexAt(AcGePoint3d(0, 0, 0));
        p2->addVertexAt(AcGePoint3d(4, 0, 0));
        p2->close();
        AcDbSpline* sp = AcDbSpline::cast(ents[12]);
        sp->open(AcDb::kForWrite);
        sp->setDegree(3);
        sp->addControlPoint(AcGePoint3d(0, 0, 0));
        sp->addControlPoint(AcGePoint3d(1, 2, 0));
        sp->addControlPoint(AcGePoint3d(2, 2, 0));
        sp->addKnot(0.0);
        sp->addKnot(1.0);
        sp->close();
        AcDbMText* mt = AcDbMText::cast(ents[14]);
        mt->open(AcDb::kForWrite);
        mt->setContents("mtext");
        mt->close();
        AcDbLeader* ld = AcDbLeader::cast(ents[16]);
        ld->open(AcDb::kForWrite);
        ld->appendVertex(AcGePoint3d(0, 0, 0));
        ld->appendVertex(AcGePoint3d(5, 5, 0));
        ld->close();
        AcDbRotatedDimension* rd = AcDbRotatedDimension::cast(ents[19]);
        rd->open(AcDb::kForWrite);
        rd->setRotation(0.5);
        rd->close();

        bool appendOk = true;
        for (int i = 0; i < count; ++i) {
            Acad::ErrorStatus es = ms->appendAcDbEntity(ents[i]);
            if (es != Acad::eOk) {
                std::cout << "- append failed for #" << i << " (" << ents[i]->isA()->name
                          << "): " << es << std::endl;
                appendOk = false;
            }
            ents[i]->close();
        }
        ms->close();
        if (!appendOk)
            return false;

        if (db.saveAs(file, DRW::AC1015, false) != Acad::eOk)
            return false;
    }

    AcDbDatabase db2;
    if (db2.readDxf(file) != Acad::eOk) {
        std::cout << "- reload failed" << std::endl;
        return false;
    }
    AcDbBlockTableRecord* ms = db2.modelSpace();
    AcDbBlockTableRecordIterator* it = 0;
    ms->newIterator(it);
    int n = 0, lwpVerts = 0;
    double ellipseRatio = 0.0, dimRotation = 0.0;
    bool mtextOk = false;
    for (; !it->done(); it->step()) {
        AcDbEntity* ent = 0;
        if (it->getEntity(ent, AcDb::kForRead) != Acad::eOk)
            continue;
        n++;
        if (AcDbPolyline::cast(ent)) {
            AcDbPolyline::Vertex v;
            AcDbPolyline::cast(ent)->getVertexAt(1, v);
            lwpVerts = (int)AcDbPolyline::cast(ent)->numVerts();
            if (!feq(v.bulge, 0.5))
                lwpVerts = -1;
        } else if (AcDbEllipse::cast(ent))
            ellipseRatio = AcDbEllipse::cast(ent)->radiusRatio();
        else if (AcDbMText::cast(ent))
            mtextOk = std::string(AcDbMText::cast(ent)->contents()) == "mtext";
        else if (AcDbRotatedDimension::cast(ent))
            dimRotation = AcDbRotatedDimension::cast(ent)->rotation();
        ent->close();
    }
    delete it;
    ms->close();
    std::remove(file);

    if (n != 25 || lwpVerts != 3 || !feq(ellipseRatio, 0.5) || !mtextOk ||
        !feq(dimRotation, 0.5)) {
        std::cout << "- round trip mismatch: n=" << n << " lwpVerts=" << lwpVerts
                  << " ellipseRatio=" << ellipseRatio << " mtext=" << mtextOk
                  << " dimRotation=" << dimRotation << std::endl;
        return false;
    }
    return true;
}

static bool testBinaryRoundTrip() {
    std::cout << "\n=== Test: Binary DXF Round Trip ===" << std::endl;

    const char* file = "test_arx_binary.dxf";
    {
        AcDbDatabase db;
        if (buildDrawing(db) != Acad::eOk)
            return false;
        if (db.saveAs(file, DRW::AC1015, true) != Acad::eOk) {
            std::cout << "- binary save failed" << std::endl;
            return false;
        }
    }
    AcDbDatabase db2;
    if (db2.readDxf(file) != Acad::eOk) {
        std::cout << "- binary reload failed" << std::endl;
        return false;
    }
    AcDbBlockTableRecord* ms = db2.modelSpace();
    AcDbBlockTableRecordIterator* it = 0;
    ms->newIterator(it);
    int n = 0;
    for (; !it->done(); it->step())
        n++;
    delete it;
    ms->close();
    std::remove(file);
    if (n != 3) {
        std::cout << "- binary round trip count wrong: " << n << std::endl;
        return false;
    }
    return true;
}

int main() {
    int failed = 0;
    if (!testCreateSaveReload())
        failed++;
    if (!testOpenCloseSemantics())
        failed++;
    if (!testCastAndIsKindOf())
        failed++;
    if (!testErase())
        failed++;
    if (!testAllEntityTypes())
        failed++;
    if (!testBinaryRoundTrip())
        failed++;

    std::cout << "\nTests: " << (6 - failed) << "/6 passed" << std::endl;
    if (failed > 0) {
        std::cout << "x " << failed << " test(s) failed" << std::endl;
        return 1;
    }
    std::cout << "OK All tests passed!" << std::endl;
    return 0;
}
