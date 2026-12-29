/* The page plan. src/spooge.h has the pages below 48 that the start-up and the disk code use. */
#ifndef PAGES_H
#define PAGES_H

#define BANK_RULES      16          /* code: src/rules/, pages 32 and 33 */
#define BANK_VIEW       17          /* code: src/view/, pages 34 and 35 */

/* Page 31 has the code of the sound (src/tune/tune_page.h). */

#define PAGE_ORIG       56          /* to 63: the original's 64K, page 56 + (address >> 13) */
#define PAGE_ISLANDS    64          /* to 70: the file of each island, from the start of its page */
#define PAGE_LAST       71          /* the file of the ending and the sound */
#define PAGE_MAP        72          /* the round's map: 256 rows of 32 */
#define PAGE_PACKED     73          /* to 75: the program as it is on the disk, at the start only */
#define PAGE_TILES      76          /* to 81: the sprites' patterns, 64 of 128 bytes in each page */

#define PAGE_SHADED     83          /* the island's tiles in our colours: 128 of 64 bytes */
#define PAGE_SENDS      84          /* the pictures that wait for their frame: see src/view/send.h */
#define PAGE_WORK       82          /* the layer over the map, the pictures and the scene */
#define PAGE_SYSTEM     10          /* the screen, and the variables of NextZXOS: file calls need them */

/* While the rules run. For text and for the card, MMU2 has PAGE_SYSTEM. */
#define AT_WORK         0x4000      /* MMU2: PAGE_WORK */
#define AT_MAP          0x0000      /* MMU0: PAGE_MAP */
#define AT_PARTS        0x2000      /* MMU1: the original's 0x8000, the parts of the island */

#endif
