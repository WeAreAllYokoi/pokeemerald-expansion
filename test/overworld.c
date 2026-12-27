#include "global.h"
#include "overworld.h"
#include "test/test.h"
#include "constants/event_objects.h"
#include "constants/maps.h"

static void SaveOnMap(MapId mapId)
{
    gMapHeader = *GetMapHeader(mapId);
    gSaveBlock1Ptr->location.mapId = mapId;
    LoadObjEventTemplatesFromHeader();
}

TEST("Loading a save made before its map gained an object keeps everyone's script and adds the object")
{
    const struct ObjectEventTemplate *declared;
    struct ObjectEventTemplate *saved = gSaveBlock1Ptr->objectEventTemplates;
    u32 last;

    SaveOnMap(MAP_ROUTE119);
    declared = gMapHeader.events->objectEvents;
    last = gMapHeader.events->objectEventCount - 1;
    ASSUME(last > 1);

    saved[last] = (struct ObjectEventTemplate) {0};
    for (u32 i = 0; i < last; i++)
        saved[i].script = NULL;
    saved[0].x = declared[0].x + 1;

    LoadSaveblockObjEventScripts();

    for (u32 i = 0; i <= last; i++)
        EXPECT_EQ(saved[i].script, declared[i].script);
    EXPECT_EQ(saved[0].x, declared[0].x + 1);
    EXPECT_EQ(saved[last].localId, declared[last].localId);
    EXPECT_EQ(saved[last].x, declared[last].x);
    EXPECT_EQ(saved[last].flagId, declared[last].flagId);
}

TEST("Loading a save made before its map lost an object clears the object")
{
    struct ObjectEventTemplate *saved = gSaveBlock1Ptr->objectEventTemplates;
    u32 count;

    SaveOnMap(MAP_ROUTE119);
    count = gMapHeader.events->objectEventCount;
    ASSUME(count < OBJECT_EVENT_TEMPLATES_COUNT);

    saved[count] = saved[0];
    saved[count].localId = count + 1;

    LoadSaveblockObjEventScripts();

    EXPECT_EQ(saved[count].localId, 0);
    EXPECT_EQ(saved[0].script, gMapHeader.events->objectEvents[0].script);
}

TEST("Loading a save with a clone whose target has changed takes the clone from the map and keeps everyone's script")
{
    const struct ObjectEventTemplate *declared;
    struct ObjectEventTemplate *saved = gSaveBlock1Ptr->objectEventTemplates;
    u32 count, clone;

    SaveOnMap(MAP_CELADON_CITY);
    declared = gMapHeader.events->objectEvents;
    count = gMapHeader.events->objectEventCount;
    for (clone = 0; clone < count && declared[clone].kind != OBJ_KIND_CLONE; clone++)
        ;
    ASSUME(clone < count);

    for (u32 i = 0; i < count; i++)
        saved[i].script = NULL;
    saved[clone].targetLocalId = OBJECT_EVENT_TEMPLATES_COUNT;

    LoadSaveblockObjEventScripts();

    EXPECT_EQ(saved[clone].targetLocalId, declared[clone].targetLocalId);
    EXPECT_EQ(saved[clone].targetMapId, declared[clone].targetMapId);
    for (u32 i = 0; i < count; i++)
    {
        if (i != clone)
            EXPECT_EQ(saved[i].script, declared[i].script);
    }
}
