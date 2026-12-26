#ifndef GUARD_REGIONS_H
#define GUARD_REGIONS_H

#include "global.h"
#include "constants/regions.h"

enum KantoSubRegion GetKantoSubregion(u32 mapSecId);
// The region of each section from FIRST_REGION_MAPSEC
extern const u8 gRegionMapSectionRegions[];

SHARED_INLINE bool32 IsRegionMapSec(u32 sectionId)
{
    return sectionId >= FIRST_REGION_MAPSEC && sectionId < REGION_MAPSECS_END;
}

// The region of an added section (FIRST_ADDED_MAPSEC to LAST_ADDED_MAPSEC): its row's, or Hoenn.
enum Region GetAddedMapSecRegion(u32 mapSecId);

SHARED_INLINE enum Region GetRegionForSectionId(u32 sectionId)
{
    if (IsRegionMapSec(sectionId))
        return gRegionMapSectionRegions[sectionId - FIRST_REGION_MAPSEC];
    if (sectionId >= FIRST_ADDED_MAPSEC)
        return GetAddedMapSecRegion(sectionId);
    if (sectionId >= KANTO_MAPSEC_START && sectionId < MAPSEC_SPECIAL_AREA)
        return REGION_KANTO;
    return REGION_HOENN;
}

SHARED_INLINE enum Region GetCurrentRegion(void)
{
    return GetRegionForSectionId(gMapHeader.regionMapSectionId);
}

#endif // GUARD_REGIONS_H
