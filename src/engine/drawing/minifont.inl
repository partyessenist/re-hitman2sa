// MiniFont is shared by the engine and renderer. PS2 ELF gives the name and
// size, and CreateDrawingState reads bit 7 first at an eight-scanline stride.
// SLUS groups the table with renderbase.cpp. The include name is provisional.
namespace
{
    enum Scanline
    {
        ooo = 0,       ooX = 1 << 5, oXo = 2 << 5, oXX = 3 << 5,
        Xoo = 4 << 5,  XoX = 5 << 5, XXo = 6 << 5, XXX = 7 << 5,
        XoXX = 11 << 4, oXoX = 5 << 4, XXXXXXXX = 255
    };
}

// Upper and lower case share all glyphs except R.
#define LETTERS(R_GLYPH)   \
    { XXX,XoX,XXX,XoX,XoX }, /* A */ \
    { XXo,XoX,XXo,XoX,XXo }, /* B */ \
    { XXX,Xoo,Xoo,Xoo,XXX }, /* C */ \
    { XXo,XoX,XoX,XoX,XXo }, /* D */ \
    { XXX,Xoo,XXX,Xoo,XXX }, /* E */ \
    { XXX,Xoo,XXX,Xoo,Xoo }, /* F */ \
    { XXX,Xoo,XoX,XoX,XXX }, /* G */ \
    { XoX,XoX,XXX,XoX,XoX }, /* H */ \
    { oXo,oXo,oXo,oXo,oXo }, /* I */ \
    { XXX,ooX,ooX,ooX,XXo }, /* J */ \
    { XoX,XoX,XXo,XoX,XoX }, /* K */ \
    { Xoo,Xoo,Xoo,Xoo,XXX }, /* L */ \
    { XoX,XXX,XoX,XoX,XoX }, /* M */ \
    { XXo,XoX,XoX,XoX,XoX }, /* N */ \
    { oXo,XoX,XoX,XoX,oXo }, /* O */ \
    { XXX,XoX,XXX,Xoo,Xoo }, /* P */ \
    { XXX,XoX,XXX,ooX,ooX }, /* Q */ \
    R_GLYPH,                        \
    { XXX,Xoo,XXX,ooX,XXX }, /* S */ \
    { XXX,oXo,oXo,oXo,oXo }, /* T */ \
    { XoX,XoX,XoX,XoX,XXX }, /* U */ \
    { XoX,XoX,XoX,XoX,oXo }, /* V */ \
    { XoX,XoX,XoX,XXX,XoX }, /* W */ \
    { XoX,XoX,oXo,XoX,XoX }, /* X */ \
    { XoX,XoX,XXX,oXo,oXo }, /* Y */ \
    { XXX,ooX,oXo,Xoo,XXX }  /* Z */
#define UPPER_R { XXX,XoX,XXo,XoX,XoX }
#define LOWER_R { XXX,XoX,XXX,XXo,XoX }
#define DOT { ooo,ooo,oXo }
#define FOUR_DOTS DOT, DOT, DOT, DOT

unsigned char MiniFont[][8] =
{
    { ooo },                         // NUL
    { oXo,XXX,XXX,XXX,oXo },
    { ooo,ooo,XXXXXXXX },
    { ooo },
    FOUR_DOTS, FOUR_DOTS, FOUR_DOTS, // 04..0f
    FOUR_DOTS, FOUR_DOTS, FOUR_DOTS, FOUR_DOTS, // 10..1f
    { ooo },                         // space
    { oXo,oXo,oXo,ooo,oXo },         // !
    { XoX,XoX },                     // "
    { oXo,XXX,oXo,XXX,oXo },         // #
    { oXX,XXo,oXo,oXX,XXo },         // $
    { XoX,ooX,oXo,Xoo,XoX },         // %
    { oXo,XoX,oXo,XoXX,oXoX },       // &
    { oXo,oXo },                     // '
    { oXo,Xoo,Xoo,Xoo,oXo },         // (
    { oXo,ooX,ooX,ooX,oXo },         // )
    { ooo,XoX,oXo,XoX },             // *
    { ooo,oXo,XXX,oXo },             // +
    { ooo,ooo,ooo,oXo,Xoo },         // ,
    { ooo,ooo,XXX },                 // -
    { ooo,ooo,ooo,ooo,oXo },         // .
    { ooX,ooX,oXo,Xoo,Xoo },         // /
    { XXX,XoX,XoX,XoX,XXX },         // 0
    { oXo,XXo,oXo,oXo,XXX },         // 1
    { XXX,ooX,XXX,Xoo,XXX },         // 2
    { XXX,ooX,XXX,ooX,XXX },         // 3
    { XoX,XoX,XXX,ooX,ooX },         // 4
    { XXX,Xoo,XXX,ooX,XXX },         // 5
    { XXX,Xoo,XXX,XoX,XXX },         // 6
    { XXX,ooX,ooX,ooX,ooX },         // 7
    { XXX,XoX,XXX,XoX,XXX },         // 8
    { XXX,XoX,XXX,ooX,XXX },         // 9
    { ooo,oXo,ooo,oXo },             // :
    { ooo,oXo,ooo,oXo,Xoo },         // ;
    { ooX,oXo,Xoo,oXo,ooX },         // <
    { ooo,XXX,ooo,XXX },             // =
    { Xoo,oXo,ooX,oXo,Xoo },         // >
    { XXX,ooX,oXo,ooo,oXo },         // ?
    { oXo,XoX,XXo,Xoo,oXX },         // @
    LETTERS(UPPER_R),
    { XXo,Xoo,Xoo,Xoo,XXo },         // [
    { Xoo,Xoo,oXo,ooX,ooX },         // backslash
    { oXX,ooX,ooX,ooX,oXX },         // ]
    { oXo,XoX },                     // ^
    { ooo,ooo,ooo,ooo,XXX },         // _
    { oXo,ooX },                     // grave
    LETTERS(LOWER_R),
    { oXX,oXo,XXo,oXo,oXX },         // {
    { oXo,oXo,oXo,oXo,oXo },         // |
    { XXo,oXo,oXX,oXo,XXo },         // }
    { oXX,XXo },                     // ~
    { XoX,oXo,XoX,oXo,XoX }          // DEL
};

#undef FOUR_DOTS
#undef DOT
#undef LOWER_R
#undef UPPER_R
#undef LETTERS
