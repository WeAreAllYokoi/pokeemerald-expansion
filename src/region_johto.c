#include "global.h"
#include "admg_region.h"

// For scripts, which call these with callnative
void InitJohto(void)
{
    ADMG_InitRegionalContent(REGION_JOHTO);
}

void RestartJohto(void)
{
    ADMG_RestartRegionalContent(REGION_JOHTO);
}
