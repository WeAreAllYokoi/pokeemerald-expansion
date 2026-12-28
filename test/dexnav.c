#include "global.h"
#include "dexnav.h"
#include "constants/species.h"
#include "test/test.h"

TEST("A regional form is a DexNav entry of its own")
{
    enum Species species1, species2;

    PARAMETRIZE { species1 = SPECIES_ZIGZAGOON; species2 = SPECIES_ZIGZAGOON_GALAR; }
    PARAMETRIZE { species1 = SPECIES_MEOWTH_ALOLA; species2 = SPECIES_MEOWTH_GALAR; }
    PARAMETRIZE { species1 = SPECIES_GROWLITHE; species2 = SPECIES_GROWLITHE_HISUI; }
    PARAMETRIZE { species1 = SPECIES_WOOPER; species2 = SPECIES_WOOPER_PALDEA; }
    PARAMETRIZE { species1 = SPECIES_TAUROS_PALDEA_COMBAT; species2 = SPECIES_TAUROS_PALDEA_BLAZE; }
    EXPECT(!IsSameDexNavEntry(species1, species2));
    EXPECT(!IsSameDexNavEntry(species2, species1));
}

TEST("A Pokémon's other forms share a DexNav entry")
{
    enum Species species1, species2;

    PARAMETRIZE { species1 = SPECIES_ZIGZAGOON; species2 = SPECIES_ZIGZAGOON; }
    PARAMETRIZE { species1 = SPECIES_ZIGZAGOON_GALAR; species2 = SPECIES_ZIGZAGOON_GALAR; }
    PARAMETRIZE { species1 = SPECIES_UNOWN; species2 = SPECIES_UNOWN_B; }
    PARAMETRIZE { species1 = SPECIES_BURMY_PLANT; species2 = SPECIES_BURMY_SANDY; }
    EXPECT(IsSameDexNavEntry(species1, species2));
}

TEST("Different Pokémon of one region are different DexNav entries")
{
    EXPECT(!IsSameDexNavEntry(SPECIES_ZIGZAGOON_GALAR, SPECIES_MEOWTH_GALAR));
}
