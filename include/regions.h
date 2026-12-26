#ifndef GUARD_REGIONS_H
#define GUARD_REGIONS_H

#include "global.h"
#include "constants/regions.h"

enum KantoSubRegion GetKantoSubregion(u32 mapSecId);
extern const u8 gMapSectionRegions[];
// The region of an added section (FIRST_ADDED_MAPSEC and up): its row's, or Hoenn.
enum Region GetAddedMapSecRegion(u32 mapSecId);

SHARED_INLINE enum Region GetRegionForSectionId(u32 sectionId)
{
    if (sectionId >= FIRST_ADDED_MAPSEC)
        return GetAddedMapSecRegion(sectionId);
    if (sectionId < MAPSEC_COUNT && gMapSectionRegions[sectionId] != REGION_NONE)
        return gMapSectionRegions[sectionId];
    if (sectionId >= KANTO_MAPSEC_START && sectionId < MAPSEC_SPECIAL_AREA)
        return REGION_KANTO;
    return REGION_HOENN;
}

SHARED_INLINE enum Region GetCurrentRegion(void)
{
    return GetRegionForSectionId(gMapHeader.regionMapSectionId);
}

#endif // GUARD_REGIONS_H
