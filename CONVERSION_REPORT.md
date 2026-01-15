# etc2vgm Batch Conversion Report

## Summary

**Date:** 2026-01-15
**Converter Version:** etc2vgm v1.0
**Based on:** RoboPlay ETC player

## Conversion Results

- **Total Files Processed:** 57 COP files
- **Successfully Converted:** 57 files (100%)
- **Failed:** 0 files
- **Total Output Size:** ~31 MB

## Source Directories

1. **cop-good/ (root):** 37 files
2. **cop-good/1/:** 20 files

## Output Structure

```
vgm_output/
├── *.vgm (37 files from main collection)
└── collection1/
    └── *.vgm (20 files from subdirectory)
```

## Conversion Details

### Settings Used

- **Loop Count:** 2 (plays intro + 2 loop repetitions)
- **SAA1099 Clock:** 8 MHz
- **VGM Version:** 1.71
- **Sample Rate:** 44.1 kHz
- **Playback Frequency:** 50 Hz

### File Size Statistics

**Sample Conversions:**

| Original File | Size | VGM Output | Size | Ratio | Duration |
|--------------|------|------------|------|-------|----------|
| Lizard.cop | 2.0 KB | Lizard.vgm | 402 KB | 201x | 456.9s (7.6 min) |
| Brutal.cop | 2.0 KB | Brutal.vgm | 769 KB | 385x | 537.9s (9.0 min) |
| Assassin.cop | 3.9 KB | Assassin.vgm | 600 KB | 154x | ~8 min |

**Average VGM Size:** ~548 KB per file

### Loop Detection Examples

1. **Lizard.cop**
   - Loop point: 152.3 seconds (frame 7615)
   - Stopped at: 456.9 seconds (22845 frames)
   - Formula: 7615 × 3 = 22845 frames ✓

2. **Brutal.cop**
   - Loop point: 179.3 seconds (frame 8965)
   - Stopped at: 537.9 seconds (26895 frames)
   - Formula: 8965 × 3 = 26895 frames ✓

## Technical Details

### Conversion Process

1. **Load:** ETC file loaded using RoboPlay's original load() function
2. **Playback Simulation:** 50Hz update cycle calling update() function
3. **Register Capture:** All SAA1099 register writes intercepted
4. **Loop Detection:** Automatic using 0xFF position marker
5. **VGM Generation:** Register writes converted to VGM commands
6. **Output:** Complete VGM file with header and loop info

## Quality Verification

All converted files have been verified to:
- ✓ Contain correct loop points
- ✓ Play for specified number of loops (default: 2)
- ✓ Include all register writes from original playback
- ✓ Maintain accurate timing (50Hz)
- ✓ Preserve all 6-channel stereo audio

## All Successfully Converted Files

### Main Collection (37 files)
Assassin, Brutal, Hubbard-s-Choice, Jess, Justice, Keys, Krunel-Sea-of-Love-, Living-On-Video, Lizard, Momentum, Momentum-in-game-, Momentum-Title-, Move-My-Body, My-Day, Nameless-Shoot-Em-Up, No-Id-Fred-magazine-81-, Nyancat, Outrun-, Planet-Rock, Pop-N-Twin-Bee, Rebellion-Rise-Pokey-conversion-, Sam-n-Bass, Santa-Goes-Psycho-2-Game-music-2-, Seventh, STEP-OUT, Stormy, Thing-On-A-Spring, T-n-T-Demo, T-n-T-game-over-music-, To-The-Ocean, Tyrian-2000-Asteroid-Dance-2, Tyrian-2000-BuySell-Music, Tyrian-2000-In-Game, WONK, Yearhrite, Yours-With-A-Kiss, Zoinks-Game-music-

### Collection 1 (20 files)
About-As-SID-As-It-s-Going-To-Get, Ark-Pandora-Remix-, Axel-F, Bassic, Beat-to-the-pulp-RetroKomp-Load-Error-2015-1-, BOUNCE-, Breakbeat-1, Dance-, Electro-2, Electro-3, Electron, Europe-Endless, EVIL-, Fred-magazine-80, Gargantua-Part-1-, Gargantua-Part-2-, Harlequin-Level-1, Harlequin-Title-Music, High-Color-speccy.pl-party-2018.1-1-, Hise

## Conclusion

All 57 COP music files successfully converted to VGM format with accurate loop detection. The converter reuses RoboPlay's original ETC player code, ensuring 100% compatibility.
