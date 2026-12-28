# How to add a weather

This shows how to add a weather that the game draws from a picture and a few numbers: petals that fall, embers that rise,
fireflies that hover, or a colored mist. It needs no drawing code. It's for a hack that builds its own ROM. A mod adds a
weather with the SDK's `game.Weather.Add` instead.

## 1. Draw the picture

Make an indexed PNG with 16 colors. The first color is transparent.

| Kind | Picture |
|---|---|
| Pieces | Up to 8 frames of one size, 8x8, 16x16 or 32x32 pixels, one below the other |
| Mist | One picture of 64x64 pixels whose edges meet, because it repeats over the whole screen |

This example uses `graphics/weather/petals.png`, 16 pixels wide and 64 high: four frames.

## 2. Add the constant

In `include/constants/weather.h`, add the weather right before `WEATHER_COUNT`:

```c
    WEATHER_PETALS,
    WEATHER_COUNT,
```

A save keeps this number, so after your first release only add new ones at the end. Mods' weathers start at 128
(`FIRST_ADDED_WEATHER`), and the build stops if yours reach it.

## 3. Add the row

In `src/admg_weather.c`, load the picture above `sSourceWeathers` and add a row to it:

```c
static const u8 ALIGNED(4) sPetalsTiles[] = INCGFX_U8("graphics/weather/petals.png", ".4bpp", "-mwidth 2 -mheight 2");
static const u16 ALIGNED(4) sPetalsPalette[] = INCGFX_U16("graphics/weather/petals.png", ".gbapal");

static const struct ADMG_AddedWeather sSourceWeathers[] =
{
    [WEATHER_NONE] = {0},
    [WEATHER_PETALS] =
    {
        .tiles = sPetalsTiles,
        .palette = sPetalsPalette,
        .kind = ADMG_WEATHER_PIECES,
        .countsAs = WEATHER_SUNNY,
        .pieceSize = ADMG_WEATHER_PIECE_16x16,
        .pieceCount = 16,
        .frameCount = 4,
        .frameDelay = 12,
        .speedX = -96,
        .speedY = 128,
        .swayX = 10,
        .swaySpeed = 2,
    },
};
```

`-mwidth` and `-mheight` are the frame's size in tiles of 8 pixels. Leave them out for a mist.

`struct ADMG_AddedWeather` in `include/field_weather.h` explains every field. These decide the most:

- **`countsAs`** is the game weather whose rules yours follows. With `WEATHER_RAIN`, battles start in rain and Pokémon that
  evolve in rain can evolve. Left out, it is `WEATHER_NONE`. It can't be another weather you added.
- **`speedY`** is in 1/256 pixels a frame. Above 0 the pieces fall, below 0 they rise, and with 0 for both speeds they hover.
- **`darkens`** darkens the map as rain does.
- **`glows`** keeps the picture's colors at night, for fireflies or embers.
- **`strength`** is how thick a mist is, from 1 to 16. The game's fog is 12.

## 4. Use it

Set a map's weather to `WEATHER_PETALS` in Porymap or its `map.json`, or change it in a script:

```
	setweather WEATHER_PETALS
	doweather
```

It can go in a dynamic weather pool too (see [How to use Dynamic Weather](how_to_dynamic_weather.md)).

Pieces are sprites. The game has 64 at once for everything on the screen, so use fewer pieces on a map with many people.
A weather also uses one of the 16 sprite palettes. If none is free, the weather isn't drawn.
