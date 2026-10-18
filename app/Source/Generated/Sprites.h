// Сгенерировано tools/gen.py из design/. Не править руками — правь design/ и перезапусти генератор.

#pragma once

namespace tl::sprites
{
    /** Пиксельная карта: строки одинаковой длины, '.' — прозрачный пиксель. */
    struct Bitmap
    {
        int w, h;
        const char* const* rows;
    };

    inline constexpr const char* markRows[] = {
        ".....######.....",
        "...##########...",
        "..####....####..",
        ".###.....##.###.",
        ".##....####..##.",
        "###..####....###",
        "##...##..##...##",
        "##.....####...##",
        "##...####.....##",
        "##...##..##...##",
        "###....####..###",
        ".##..####....##.",
        ".###.##.....###.",
        "..####....####..",
        "...##########...",
        ".....######....."
    };
    inline constexpr Bitmap mark { 16, 16, markRows };

    inline constexpr const char* wordmarkRows[] = {
        "######.#####..######.##...##..####..##......###..###..#####.",
        "..##...##..##.##.....###.###.##..##.##.....##..##..##.##..##",
        "..##...##..##.##.....#######.##..##.##.....##..##..##.##..##",
        "..##...#####..#####..##.#.##.##..##.##.....##..##..##.#####.",
        "..##...##.##..##.....##...##.##..##.##.....##..##..##.##....",
        "..##...##..##.##.....##...##.##..##.##.....##..##..##.##....",
        "..##...##..##.######.##...##..####..######..###..###..##...."
    };
    inline constexpr Bitmap wordmark { 60, 7, wordmarkRows };

    inline constexpr const char* iconRecRows[] = {
        "..####..",
        ".######.",
        "########",
        "########",
        "########",
        "########",
        ".######.",
        "..####.."
    };
    inline constexpr Bitmap iconRec { 8, 8, iconRecRows };

    inline constexpr const char* iconPlayRows[] = {
        "##......",
        "####....",
        "######..",
        "########",
        "########",
        "######..",
        "####....",
        "##......"
    };
    inline constexpr Bitmap iconPlay { 8, 8, iconPlayRows };

    inline constexpr const char* iconStopRows[] = {
        "........",
        ".######.",
        ".######.",
        ".######.",
        ".######.",
        ".######.",
        ".######.",
        "........"
    };
    inline constexpr Bitmap iconStop { 8, 8, iconStopRows };

    inline constexpr const char* iconBreakRows[] = {
        "........",
        ".##..##.",
        ".##..##.",
        ".##..##.",
        ".##..##.",
        ".##..##.",
        ".##..##.",
        "........"
    };
    inline constexpr Bitmap iconBreak { 8, 8, iconBreakRows };

    inline constexpr const char* iconLoopRows[] = {
        "........",
        "........",
        ".##..##.",
        "#..##..#",
        "#..##..#",
        ".##..##.",
        "........",
        "........"
    };
    inline constexpr Bitmap iconLoop { 8, 8, iconLoopRows };

    inline constexpr const char* iconUndoRows[] = {
        "........",
        "..#.....",
        ".##.....",
        "#######.",
        ".##....#",
        "..#....#",
        "......#.",
        "..####.."
    };
    inline constexpr Bitmap iconUndo { 8, 8, iconUndoRows };

    inline constexpr const char* iconNextRows[] = {
        "........",
        "#..#...#",
        "##.##..#",
        "######.#",
        "######.#",
        "##.##..#",
        "#..#...#",
        "........"
    };
    inline constexpr Bitmap iconNext { 8, 8, iconNextRows };

    inline constexpr const char* iconBassRows[] = {
        "...##...",
        "...##...",
        "...##...",
        "...##...",
        "########",
        ".######.",
        "..####..",
        "...##..."
    };
    inline constexpr Bitmap iconBass { 8, 8, iconBassRows };

    inline constexpr const char* iconPompeRows[] = {
        "........",
        "...#...#",
        "...#...#",
        "...#...#",
        "...#...#",
        ".#.#.#.#",
        ".#.#.#.#",
        ".#.#.#.#"
    };
    inline constexpr Bitmap iconPompe { 8, 8, iconPompeRows };

    inline constexpr const char* iconSoloRows[] = {
        "...####.",
        "...#..##",
        "...#....",
        "...#....",
        "...#....",
        ".###....",
        "####....",
        ".##....."
    };
    inline constexpr Bitmap iconSolo { 8, 8, iconSoloRows };

    inline constexpr const char* iconDrumsRows[] = {
        ".#....#.",
        "..#..#..",
        ".######.",
        "#......#",
        "########",
        "#......#",
        "#......#",
        ".######."
    };
    inline constexpr Bitmap iconDrums { 8, 8, iconDrumsRows };

    inline constexpr const char* iconWaveRows[] = {
        "........",
        "........",
        "####...#",
        "...#...#",
        "...#...#",
        "...#####",
        "........",
        "........"
    };
    inline constexpr Bitmap iconWave { 8, 8, iconWaveRows };

    inline constexpr const char* iconSpaceRows[] = {
        "........",
        "........",
        "........",
        "#......#",
        "#......#",
        "########",
        "........",
        "........"
    };
    inline constexpr Bitmap iconSpace { 8, 8, iconSpaceRows };

    inline constexpr const char* iconUpRows[] = {
        "...##...",
        "..####..",
        ".######.",
        "########",
        "...##...",
        "...##...",
        "...##...",
        "...##..."
    };
    inline constexpr Bitmap iconUp { 8, 8, iconUpRows };

    inline constexpr const char* iconDownRows[] = {
        "...##...",
        "...##...",
        "...##...",
        "...##...",
        "########",
        ".######.",
        "..####..",
        "...##..."
    };
    inline constexpr Bitmap iconDown { 8, 8, iconDownRows };

    // Джанго: 16×24, лицом вправо, ноги на строке 22.
    // Буквы: K — dj-hair, H — dj-shine, F — dj-skin, S — dj-suit, W — dj-shirt, E — dj-ember, B — dj-wood, b — dj-wood-edge, . — прозрачный
    inline constexpr const char* djangoIdle0Rows[] = {
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFKFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        ".....SWKKWS.....",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbb.SSS....",
        "..bbbbS..SSS....",
        "....SSS..SSS....",
        "....SSS..SSS....",
        "...KKKK..KKKKK..",
        "................"
    };
    inline constexpr Bitmap djangoIdle0 { 16, 24, djangoIdle0Rows };

    inline constexpr const char* djangoIdle1Rows[] = {
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFKFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        ".....SWKKWS.....",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbb.SSS....",
        "..bbbbS..SSS....",
        "....SSS..SSS....",
        "....SSS..SSSKKK.",
        "...KKKK..KKKK...",
        "................"
    };
    inline constexpr Bitmap djangoIdle1 { 16, 24, djangoIdle1Rows };

    inline constexpr const char* djangoRun0Rows[] = {
        "................",
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFKFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        ".....SWKKWS.....",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbb..SSS...",
        ".Sbbbb.....SSS..",
        "KKS.........SSKK",
        "KK..........KKKK",
        "................"
    };
    inline constexpr Bitmap djangoRun0 { 16, 24, djangoRun0Rows };

    inline constexpr const char* djangoRun1Rows[] = {
        "................",
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFKFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        ".....SWKKWS.....",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbbSSS.....",
        "..bbbbS.SSSKK...",
        "...KKKK..KKKK...",
        "................",
        "................"
    };
    inline constexpr Bitmap djangoRun1 { 16, 24, djangoRun1Rows };

    inline constexpr const char* djangoRun2Rows[] = {
        "................",
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFKFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        ".....SWKKWS.....",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbb.SSS....",
        "..bbbb....SSS...",
        "..SSS......SSKK.",
        ".KKKK......KKKK.",
        "................"
    };
    inline constexpr Bitmap djangoRun2 { 16, 24, djangoRun2Rows };

    inline constexpr const char* djangoJumpRows[] = {
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFKFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        ".....SWKKWS.....",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbbSSSS....",
        "..bbbb...SSSSSKK",
        ".SSS.......SKKK.",
        "KKS.............",
        "KK..............",
        "................"
    };
    inline constexpr Bitmap djangoJump { 16, 24, djangoJumpRows };

    inline constexpr const char* djangoStrum0Rows[] = {
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFKFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        ".....SWKKWS.....",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBFSSWSSSbb..",
        ".BBBBFBSSSbbSS..",
        "BBBBKBBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbb.SSS....",
        "..bbbbS..SSS....",
        "....SSS..SSS....",
        "....SSS..SSS....",
        "...KKKK..KKKKK..",
        "................"
    };
    inline constexpr Bitmap djangoStrum0 { 16, 24, djangoStrum0Rows };

    inline constexpr const char* djangoStrum1Rows[] = {
        "................",
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFKFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKBBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBFbb.SSS....",
        "..bbbFS..SSS....",
        "....SSS..SSS....",
        "....SSS..SSS....",
        "...KKKK..KKKKK..",
        "................"
    };
    inline constexpr Bitmap djangoStrum1 { 16, 24, djangoStrum1Rows };

    inline constexpr const char* djangoLookRows[] = {
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFFKFFFF..",
        "..KKFFFFFFFFFFF.",
        "..KKFFFFFFFFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        ".....SWKKWS.....",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbb.SSS....",
        "..bbbbS..SSS....",
        "....SSS..SSS....",
        "....SSS..SSS....",
        "...KKKK..KKKKK..",
        "................"
    };
    inline constexpr Bitmap djangoLook { 16, 24, djangoLookRows };

    inline constexpr const char* djangoBowRows[] = {
        "................",
        "................",
        "................",
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKFFFF..",
        "..KKFFFFFFFFFFF.",
        "..KKFFFFFKKFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF.K",
        "...SSFFFFFFFFWbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbb.SSS....",
        "..bbbbS..SSS....",
        "....SSS..SSS....",
        "....SSS..SSS....",
        "...KKKK..KKKKK..",
        "................"
    };
    inline constexpr Bitmap djangoBow { 16, 24, djangoBowRows };

    inline constexpr const char* djangoBonkRows[] = {
        "................",
        "....KKKKKK......",
        "..KKKKKKKKKK....",
        ".KKKKKKHHHHKK...",
        ".KKKKKKKKKKKKK..",
        ".KKKKKKKFFFFFK..",
        ".KKKKFFFKKKFFF..",
        "..KKFFFFFFFFFFF.",
        "..KKFFFFKFKFFFFF",
        "...KFFFFFFKKKKF.",
        "....FFFFFFFFFF..",
        ".....FFFFFFFFWWE",
        "....SSSWWSSSS..K",
        "...SSSSSWSSSFSbK",
        "..BBBBSSWSSSbb..",
        ".BBBBBBSSSbbSS..",
        "BBBBKFBbbbSSSS..",
        "BBBBBBBbSSSSS...",
        ".BBBBBbb.SSS....",
        "..bbbbS..SSS....",
        "....SSS..SSS....",
        "....SSS..SSSKKK.",
        "...KKKK..KKKK...",
        "................"
    };
    inline constexpr Bitmap djangoBonk { 16, 24, djangoBonkRows };

    inline constexpr const char* djangoDuckRows[] = {
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "................",
        "......KKKKKK....",
        "....KKKKKKHHKK..",
        "...KKKKKKKKFFFK.",
        "...KKKFFFKKFFFF.",
        "....KFFFFFKKKKF.",
        ".....FFFFFFFFWWE",
        "..BBBSSWKKWSS..K",
        ".BBBBBSSSWSSSSbK",
        "BBBBKFBbbbSSSSb.",
        "BBBBBBBbSSSSSS..",
        ".BBBBBbbSSSSSS..",
        "..bbbb.SSS.SSS..",
        "......SSS..SSSK.",
        ".....KKKK.KKKK..",
        "................"
    };
    inline constexpr Bitmap djangoDuck { 16, 24, djangoDuckRows };

    constexpr int djangoFeetRow = 22;

    // Мини-игра «Бегом на джем»: препятствия, пластинки, нота, лампа. Буквы — как у Джанго.
    inline constexpr const char* gameStandRows[] = {
        "SSSSSSSSSS",
        "SWWWWWWWWS",
        "SWKWKKWKWS",
        "SWWWWWWWWS",
        "SWKKWKWKWS",
        "SSSSSSSSSS",
        "....SS....",
        "....SS....",
        "....SS....",
        "....SS....",
        "....SS....",
        "....SS....",
        "...SSSS...",
        "..SS..SS..",
        ".SS....SS."
    };
    inline constexpr Bitmap gameStand { 10, 15, gameStandRows };

    inline constexpr const char* gameAmpRows[] = {
        "...SSSSSS...",
        "...S....S...",
        "SSSSSSSSSSSS",
        "SBBBBBBBBBBS",
        "SBbBbBbBbBbS",
        "SBBbBbBbBbBS",
        "SBbBbBbBbBbS",
        "SBBBBBBBBBBS",
        "SWSESWSSSSSS",
        "SSSSSSSSSSSS"
    };
    inline constexpr Bitmap gameAmp { 12, 10, gameAmpRows };

    inline constexpr const char* gameDomraCaseRows[] = {
        "....SSSSSS........",
        "..SSBBBBBBSS......",
        ".SBBBBBBBBBBSSSSSS",
        "SBBBBBEBBBBBBBBBBS",
        ".SBBBBBBBBBBSSSSSS",
        "..SSBBBBBBSS......",
        "....SSSSSS........"
    };
    inline constexpr Bitmap gameDomraCase { 18, 7, gameDomraCaseRows };

    inline constexpr const char* gameMicRows[] = {
        "..SSS..",
        ".SWWWS.",
        ".SWHWS.",
        ".SWWWS.",
        "..SSS..",
        "...S...",
        "...S...",
        "...S...",
        "...S...",
        "...S...",
        "...S...",
        "...S...",
        "...S...",
        "...S...",
        "...S...",
        "...S...",
        "..SSS..",
        ".SS.SS.",
        "SS...SS"
    };
    inline constexpr Bitmap gameMic { 7, 19, gameMicRows };

    inline constexpr const char* gameDisc0Rows[] = {
        "...SSS...",
        ".SSKKKSS.",
        ".SKSSSKS.",
        "SKSSSSSKS",
        "SKSSESSKS",
        "SKSSSSSKS",
        ".SKSSSKS.",
        ".SSKKKSS.",
        "...SSS..."
    };
    inline constexpr Bitmap gameDisc0 { 9, 9, gameDisc0Rows };

    inline constexpr const char* gameDisc1Rows[] = {
        "...SSS...",
        ".SSKKKSW.",
        ".SKSSSKS.",
        "SKSSSSSKS",
        "SKSSESSKS",
        "SKSSSSSKS",
        ".SKSSSKS.",
        ".WSKKKSS.",
        "...SSS..."
    };
    inline constexpr Bitmap gameDisc1 { 9, 9, gameDisc1Rows };

    inline constexpr const char* gameNoteRows[] = {
        "...####.",
        "...#..##",
        "...#....",
        "...#....",
        "...#....",
        ".###....",
        "####....",
        ".##....."
    };
    inline constexpr Bitmap gameNote { 8, 8, gameNoteRows };

    inline constexpr const char* gameLampRows[] = {
        "...##...",
        "...##...",
        "...##...",
        "...##...",
        "..####..",
        ".######.",
        "########",
        "..#..#.."
    };
    inline constexpr Bitmap gameLamp { 8, 8, gameLampRows };

}
