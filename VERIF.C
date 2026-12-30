/* VERIF.C - verifie un pilote FRMAC.SYS sans l'installer.
 *
 * Le programme relit le fichier comme le fait KEYB : il controle les
 * longueurs et les adresses, puis execute la logique d'etat pour chaque
 * touche et compare le resultat a la disposition attendue, ecrite plus bas
 * independamment de FRMAC.ASM.
 *
 *      VERIF FRMAC.SYS         touches @ et < echangees
 *      VERIF /N FRMACN.SYS     touches @ et < a leur place
 *      VERIF /T FRMAC.SYS      affiche aussi la table des touches (page 850)
 *
 * Code de retour : 0 si tout va bien, 1 sinon.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef unsigned char Byte;
typedef unsigned int  Word;

#define MAX_FILE        4096
#define SCAN_COUNT      128
#define PAGE_COUNT      2
#define MAX_DEPTH       16      /* IFF imbriques */
#define MAX_STEPS       1000    /* au-dela, la logique tourne en rond */

/* Ce que peut donner une touche, en plus d'un caractere */
#define BIOS            0x0000  /* pas traduite : le BIOS s'en charge */
#define NOTHING         0xFFFF
#define DEAD            0x0100  /* + le bit de l'accent */
#define ALT(scan)       ((scan) << 8)

/* Drapeaux, comme dans KEYBDEF.INC : numero de l'octet, puis bit */
#define CAPS_STATE      0x0040
#define ALT_SHIFT       0x0008
#define R_ALT_SHIFT     0x0308
#define EITHER_SHIFT    0x0480
#define EITHER_CTL      0x0440
#define EITHER_ALT      0x0420
#define NLS_FLAGS       5
#define GRAVE           0x40
#define DIARESIS        0x20
#define CIRCUMFLEX      0x10
#define TILDE           0x04

/* Touches de modification */
#define SHIFT           1
#define CAPS            2
#define OPTION          4       /* Option droite */
#define LEFT_ALT        8
#define CONTROL         16

#define CIRC            (DEAD | CIRCUMFLEX)
#define TREMA           (DEAD | DIARESIS)
#define GRAV            (DEAD | GRAVE)
#define TILD            (DEAD | TILDE)

/* ----- La disposition attendue ------------------------------------------ */

#define COLUMN_COUNT    6

static int columns[COLUMN_COUNT] = {
    0, SHIFT, CAPS, CAPS | SHIFT, OPTION, OPTION | SHIFT
};

typedef struct {
    int  scan;
    Word expected[COLUMN_COUNT];
} Key;

/* Page 850. Une touche absente doit rester au BIOS dans tous les cas. */
static Key layout[] = {
    /*      seule Maj   Verr  V+Maj Opt   Maj+Opt */
    { 41, { '@',  '#',  '@',  '#',  0,    0    } },
    { 86, { '<',  '>',  '<',  '>',  0,    0    } },
    {  2, { '&',  '1',  '&',  '1',  0,    0    } },
    {  3, { 0x82, '2',  0x90, '2',  0x89, 0    } },     /* e aigu */
    {  4, { '"',  '3',  '"',  '3',  0,    0    } },
    {  5, { '\'', '4',  '\'', '4',  0,    0    } },
    {  6, { '(',  '5',  '(',  '5',  '{',  '['  } },
    {  7, { 0xF5, '6',  0xF5, '6',  0xF4, 0    } },     /* paragraphe */
    {  8, { 0x8A, '7',  0xD4, '7',  0xAE, 0xAF } },     /* e grave */
    {  9, { '!',  '8',  '!',  '8',  0xAD, 0    } },
    { 10, { 0x87, '9',  0x80, '9',  0x80, 0    } },     /* c cedille */
    { 11, { 0x85, '0',  0xB7, '0',  0x9B, 0x9D } },     /* a grave */
    { 12, { ')',  0xF8, ')',  0xF8, '}',  ']'  } },
    { 13, { '-',  '_',  '-',  '_',  0,    0    } },
    { 16, { 'a',  'A',  'A',  'a',  0x91, 0x92 } },
    { 17, { 'z',  'Z',  'Z',  'z',  0,    0    } },
    { 18, { 0,    0,    0,    0,    0x88, 0    } },     /* E */
    { 19, { 0,    0,    0,    0,    0xA9, 0    } },     /* R */
    { 22, { 0,    0,    0,    0,    0xA7, 0    } },     /* U */
    { 23, { 0,    0,    0,    0,    0x8C, 0    } },     /* I */
    { 26, { CIRC, TREMA, CIRC, TREMA, 0,  0    } },
    { 27, { '$',  '*',  '$',  '*',  0,    0    } },
    { 30, { 'q',  'Q',  'Q',  'q',  0,    0    } },
    { 33, { 0,    0,    0,    0,    0x9F, 0    } },     /* F */
    { 38, { 0,    0,    0,    0,    0xAA, '|'  } },     /* L */
    { 39, { 'm',  'M',  'M',  'm',  0xE6, 0    } },
    { 40, { 0x97, '%',  0xEB, '%',  0,    0    } },     /* u grave */
    { 43, { GRAV, 0x9C, GRAV, 0x9C, 0,    0    } },
    { 44, { 'w',  'W',  'W',  'w',  0,    0    } },
    { 46, { 0,    0,    0,    0,    0xB8, 0xBD } },     /* C */
    { 48, { 0,    0,    0,    0,    0xE1, 0    } },     /* B */
    { 49, { 0,    0,    0,    0,    TILD, 0    } },     /* N */
    { 50, { ',',  '?',  ',',  '?',  0,    0xA8 } },
    { 51, { ';',  '.',  ';',  '.',  0,    0    } },
    { 52, { ':',  '/',  ':',  '/',  0xF6, '\\' } },
    { 53, { '=',  '+',  '=',  '+',  0,    0xF1 } }
};

/* Ce qui change en page 437, ou manquent des majuscules accentuees */
typedef struct {
    int  scan, column;
    Word expected;
} Difference;

static Difference differences437[] = {
    {  7, 0, 0x15 }, {  7, 2, 0x15 }, {  7, 4, 0x14 },
    {  8, 2, 0x8A }, { 11, 2, 0x85 }, { 40, 2, 0x97 },
    { 11, 4, BIOS }, { 11, 5, BIOS }, { 19, 4, BIOS },
    { 46, 4, BIOS }, { 46, 5, 0x9B }
};

/* Alt gauche et Ctrl */
typedef struct {
    int  scan, modifiers;
    Word expected;
} Combination;

static Combination combinations[] = {
    { 16, LEFT_ALT, ALT(30) }, { 17, LEFT_ALT, ALT(44) },
    { 30, LEFT_ALT, ALT(16) }, { 39, LEFT_ALT, ALT(50) },
    { 44, LEFT_ALT, ALT(17) }, { 50, LEFT_ALT, NOTHING },
    { 18, LEFT_ALT, BIOS },
    { 16, CONTROL, 1 },   { 17, CONTROL, 26 }, { 30, CONTROL, 17 },
    { 39, CONTROL, 13 },  { 44, CONTROL, 23 }, { 50, CONTROL, NOTHING },
    { 7,  CONTROL, 30 },  { 13, CONTROL, 31 }, { 12, CONTROL, NOTHING },
    { 46, CONTROL, BIOS }
};

/* Accents : pour chaque lettre, le caractere en page 850 puis 437.
 * 0 : l'accent est tape seul, avec un bip, puis la lettre. */
typedef struct {
    int  accent, scan, modifiers;
    Word expected[PAGE_COUNT];
} Accent;

static Accent accents[] = {
    { CIRCUMFLEX, 16, 0,     { 0x83, 0x83 } },
    { CIRCUMFLEX, 18, 0,     { 0x88, 0x88 } },
    { CIRCUMFLEX, 23, 0,     { 0x8C, 0x8C } },
    { CIRCUMFLEX, 24, 0,     { 0x93, 0x93 } },
    { CIRCUMFLEX, 22, 0,     { 0x96, 0x96 } },
    { CIRCUMFLEX, 16, SHIFT, { 0xB6, 0 } },
    { CIRCUMFLEX, 18, SHIFT, { 0xD2, 0 } },
    { CIRCUMFLEX, 18, CAPS,  { 0xD2, 0 } },
    { CIRCUMFLEX, 18, CAPS | SHIFT, { 0x88, 0x88 } },
    { CIRCUMFLEX, 23, SHIFT, { 0xD7, 0 } },
    { CIRCUMFLEX, 24, SHIFT, { 0xE2, 0 } },
    { CIRCUMFLEX, 22, SHIFT, { 0xEA, 0 } },
    { CIRCUMFLEX, 57, 0,     { '^', '^' } },
    { CIRCUMFLEX, 45, 0,     { 0, 0 } },
    { DIARESIS,   16, 0,     { 0x84, 0x84 } },
    { DIARESIS,   18, 0,     { 0x89, 0x89 } },
    { DIARESIS,   23, 0,     { 0x8B, 0x8B } },
    { DIARESIS,   24, 0,     { 0x94, 0x94 } },
    { DIARESIS,   22, 0,     { 0x81, 0x81 } },
    { DIARESIS,   21, 0,     { 0x98, 0x98 } },
    { DIARESIS,   16, SHIFT, { 0x8E, 0x8E } },
    { DIARESIS,   18, SHIFT, { 0xD3, 0 } },
    { DIARESIS,   23, SHIFT, { 0xD8, 0 } },
    { DIARESIS,   24, SHIFT, { 0x99, 0x99 } },
    { DIARESIS,   22, SHIFT, { 0x9A, 0x9A } },
    { DIARESIS,   57, 0,     { 0xF9, 0xF9 } },
    { DIARESIS,   45, 0,     { 0, 0 } },
    { GRAVE,      16, 0,     { 0x85, 0x85 } },
    { GRAVE,      18, 0,     { 0x8A, 0x8A } },
    { GRAVE,      23, 0,     { 0x8D, 0x8D } },
    { GRAVE,      24, 0,     { 0x95, 0x95 } },
    { GRAVE,      22, 0,     { 0x97, 0x97 } },
    { GRAVE,      16, SHIFT, { 0xB7, 0 } },
    { GRAVE,      18, SHIFT, { 0xD4, 0 } },
    { GRAVE,      23, SHIFT, { 0xDE, 0 } },
    { GRAVE,      24, SHIFT, { 0xE3, 0 } },
    { GRAVE,      22, SHIFT, { 0xEB, 0 } },
    { GRAVE,      57, 0,     { '`', '`' } },
    { GRAVE,      45, 0,     { 0, 0 } },
    { TILDE,      49, 0,     { 0xA4, 0xA4 } },
    { TILDE,      49, SHIFT, { 0xA5, 0xA5 } },
    { TILDE,      16, 0,     { 0xC6, 0 } },
    { TILDE,      24, 0,     { 0xE4, 0 } },
    { TILDE,      16, SHIFT, { 0xC7, 0 } },
    { TILDE,      24, SHIFT, { 0xE5, 0 } },
    { TILDE,      57, 0,     { '~', '~' } },
    { TILDE,      45, 0,     { 0, 0 } }
};

#define LENGTH(table)   (sizeof(table) / sizeof(table[0]))

/* ----- Le fichier ------------------------------------------------------- */

static Byte data[MAX_FILE];
static Word fileSize;
static int  failures;

static Word logic, logicEnd;            /* positions dans data[] */
static Word common;
static Word pages[PAGE_COUNT];          /* 850, puis 437 */
static Word pageNumbers[PAGE_COUNT] = { 850, 437 };

static void result(char *name, int ok)
{
    printf("%-52s %s\n", name, ok ? "OK" : "ECHEC");
    if (!ok)
        failures++;
}

/* Un fichier mal construit ne peut pas etre teste plus loin. */
static void require(int condition, char *message)
{
    if (!condition) {
        result("Structure du fichier", 0);
        printf("  %s\n", message);
        exit(1);
    }
}

static Byte byteAt(Word position)
{
    require(position < fileSize, "une adresse sort du fichier");
    return data[position];
}

static Word wordAt(Word position)
{
    return byteAt(position) | (byteAt(position + 1) << 8);
}

static Word pointerAt(Word position)
{
    require(wordAt(position + 2) == 0, "une adresse sort du fichier");
    return wordAt(position);
}

static void loadFile(char *name)
{
    FILE *file;

    file = fopen(name, "rb");
    if (file == NULL) {
        printf("Fichier introuvable : %s\n", name);
        exit(1);
    }
    fileSize = fread(data, 1, MAX_FILE, file);
    require(fgetc(file) == EOF, "le fichier est trop long");
    fclose(file);
}

/* ----- La structure ----------------------------------------------------- */

static int isDeadKeyState(int state)
{
    return state == 1 || state == 2 || state == 24;
}

/* Controle les longueurs d'une section, etat par etat. */
static void checkSection(Word section, Word pageNumber, Word maximum)
{
    Word position, stateEnd, table, length;
    int  options;

    require(wordAt(section) <= maximum, "section plus longue qu'annonce");
    require(wordAt(section + 2) == pageNumber, "mauvaise page de codes");

    position = section + 4;
    while (wordAt(position) != 0) {
        stateEnd = position + wordAt(position);
        table = position + 7;
        if (isDeadKeyState(byteAt(position + 2)))
            table += 2 + 3 * wordAt(table);
        else {
            while (wordAt(table) != 0) {
                options = byteAt(table + 2);
                require(options & 0x40, "type de table inconnu");
                length = byteAt(table + 3) * (options & 0x80 ? 2 : 3);
                require(wordAt(table) - 4 == length,
                        "longueur de table fausse");
                table += wordAt(table);
            }
            table += 2;
        }
        require(table == stateEnd, "longueur d'etat fausse");
        position = stateEnd;
    }
    require(position + 2 == section + wordAt(section),
            "longueur de section fausse");
}

static void checkStructure(void)
{
    Word language, entry;
    int  i, page;

    for (i = 0; i < 8; i++)
        require(byteAt(i) == (Byte)"\377KEYB   "[i], "signature absente");
    require(wordAt(24) == 1 && wordAt(26) == 1, "une seule langue attendue");
    require(byteAt(28) == 'F' && byteAt(29) == 'R', "langue FR attendue");
    require(wordAt(34) == 189, "clavier 189 attendu");

    language = pointerAt(30);
    require(pointerAt(36) == language, "deux entrees de langue");
    require(byteAt(language) == 'F' && byteAt(language + 1) == 'R'
            && wordAt(language + 2) == 189, "entree de langue fausse");
    require(byteAt(language + 9) == PAGE_COUNT, "deux pages attendues");

    logic = pointerAt(language + 4);
    logicEnd = logic + wordAt(logic);
    require(wordAt(logic) <= wordAt(20), "logique plus longue qu'annonce");

    common = logicEnd;                  /* KEYB la cherche juste apres */
    checkSection(common, 0xFFFF, wordAt(16));

    for (page = 0; page < PAGE_COUNT; page++) {
        for (i = 0; i < PAGE_COUNT; i++) {
            entry = language + 10 + 6 * i;
            if (wordAt(entry) == pageNumbers[page])
                pages[page] = pointerAt(entry + 2);
        }
        require(pages[page] != 0, "page de codes absente");
        checkSection(pages[page], pageNumbers[page], wordAt(18));
    }
    result("Structure du fichier", 1);
}

/* ----- KEYB en miniature ------------------------------------------------ */

static Byte flags[8];                   /* indices : numeros de drapeaux */
static int  activePage;
static Word typedError;                 /* accent tape seul, ou 0 */
static int  beeped;

/* Position de l'etat dans la section, ou 0. */
static Word findState(Word section, int state)
{
    Word position;

    for (position = section + 4; wordAt(position) != 0;
         position += wordAt(position))
        if (byteAt(position + 2) == (Byte)state)
            return position;
    return 0;
}

/* Cherche la touche dans un etat d'une section. */
static int translateIn(Word section, int state, int scan, Word *output)
{
    Word position, table, i, entrySize;

    position = findState(section, state);
    if (position == 0)
        return 0;
    table = position + 7;

    if (isDeadKeyState(state)) {
        for (i = 0; i < wordAt(table); i++)
            if (byteAt(table + 2 + 3 * i) == (Byte)scan) {
                *output = DEAD | byteAt(table + 4 + 3 * i);
                return 1;
            }
        return 0;
    }

    for (; wordAt(table) != 0; table += wordAt(table)) {
        entrySize = byteAt(table + 2) & 0x80 ? 2 : 3;
        for (i = table + 4; i < table + wordAt(table); i += entrySize)
            if (byteAt(i) == (Byte)scan) {
                *output = byteAt(i + 1);
                if (entrySize == 3 && (*output == 0 || *output == 0xFF))
                    *output |= byteAt(i + 2) << 8;
                return 1;
            }
    }
    return 0;
}

static int translate(int state, int scan, Word *output)
{
    return translateIn(pages[activePage], state, scan, output)
           || translateIn(common, state, scan, output);
}

static Word errorCharacter(int state)
{
    Word position;

    position = findState(pages[activePage], state);
    if (position == 0)
        position = findState(common, state);
    require(position != 0, "caractere d'erreur absent");
    return byteAt(position + 5);
}

static void setFlag(Word flag)
{
    flags[flag >> 8] |= (Byte)flag;
}

static void setFlags(int modifiers, int accent)
{
    memset(flags, 0, sizeof(flags));
    if (modifiers & SHIFT)
        setFlag(EITHER_SHIFT);
    if (modifiers & CAPS)
        setFlag(CAPS_STATE);
    if (modifiers & CONTROL)
        setFlag(EITHER_CTL);
    if (modifiers & (LEFT_ALT | OPTION)) {
        setFlag(EITHER_ALT);
        setFlag(ALT_SHIFT);
    }
    if (modifiers & OPTION)
        setFlag(R_ALT_SHIFT);
    flags[NLS_FLAGS] = (Byte)accent;
}

/* Execute la logique d'etat. accent : la touche morte en attente, ou 0. */
static Word pressKey(int scan, int modifiers, int accent)
{
    int  active[MAX_DEPTH];     /* faut-il executer, a chaque niveau d'IFF */
    int  depth, command, condition, steps, exitIfFound;
    Word position, output;

    setFlags(modifiers, accent);
    typedError = 0;
    beeped = 0;
    exitIfFound = 0;
    depth = 0;
    active[0] = 1;

    position = logic + 4;
    for (steps = 0; position < logicEnd; steps++) {
        require(steps < MAX_STEPS, "la logique ne s'arrete pas");
        command = byteAt(position);
        switch (command & 0xF0) {

        case 0x00:                      /* IFF */
        case 0x10:                      /* ANDF */
            condition = (flags[command & 7] & byteAt(position + 1)) != 0;
            if (command & 8)
                condition = !condition;
            if ((command & 0xF0) == 0x00) {
                require(depth + 1 < MAX_DEPTH, "trop d'IFF imbriques");
                active[depth + 1] = active[depth];
                depth++;
            }
            active[depth] = active[depth] && condition;
            position += 2;
            break;

        case 0x20:                      /* ELSEF */
            require(depth > 0, "ELSEF sans IFF");
            active[depth] = active[depth - 1] && !active[depth];
            position++;
            break;

        case 0x30:                      /* ENDIFF */
            require(depth > 0, "ENDIFF sans IFF");
            depth--;
            position++;
            break;

        case 0x40:                      /* XLATT */
        case 0x60:                      /* SET_FLAG */
            if (active[depth]
                && translate(byteAt(position + 1), scan, &output)) {
                require(exitIfFound, "EXIT_IF_FOUND attendu");
                return output;
            }
            position += 2;
            break;

        case 0x50:                      /* LOGIC_OPTION */
            exitIfFound = byteAt(position + 1) & 0x80;
            position += 2;
            break;

        case 0x70:                      /* PUT_ERROR_CHAR */
            if (active[depth])
                typedError = errorCharacter(byteAt(position + 1));
            position += 2;
            break;

        case 0x80:                      /* IFKBD, pour un clavier etendu */
            require(depth + 1 < MAX_DEPTH, "trop d'IFF imbriques");
            condition = (wordAt(position + 1) & 0x1000) != 0;
            active[depth + 1] = active[depth] && condition;
            depth++;
            position += 3;
            break;

        case 0x90:                      /* KGOTO, ou sortie */
            if (active[depth]) {
                if (command & 0x0F)
                    return BIOS;
                position += wordAt(position + 1);
            }
            position += 3;
            break;

        case 0xA0:                      /* BEEP */
            if (active[depth])
                beeped = 1;
            position++;
            break;

        case 0xB0:                      /* RESET_NLS */
            if (active[depth])
                flags[NLS_FLAGS] = 0;
            position++;
            break;

        default:
            require(0, "commande inconnue");
        }
    }
    return BIOS;
}

/* ----- Les tests -------------------------------------------------------- */

static int swapped = 1;                 /* touches @ et < echangees */

/* Le code que DOS recoit pour une touche de layout[]. */
static int receivedScan(int scan)
{
    if (swapped && (scan == 41 || scan == 86))
        return 41 + 86 - scan;
    return scan;
}

static int compare(char *what, int scan, int modifiers,
                   Word found, Word expected)
{
    if (found == expected)
        return 1;
    printf("  page %u, %stouche %d, modificateurs %d : %04X au lieu de %04X\n",
           pageNumbers[activePage], what, scan, modifiers, found, expected);
    return 0;
}

/* Toutes les touches, y compris celles que le pilote doit laisser. */
static int testLayout(void)
{
    static Word expected[SCAN_COUNT][COLUMN_COUNT];
    int i, column, scan, ok;

    memset(expected, 0, sizeof(expected));
    for (i = 0; i < LENGTH(layout); i++)
        memcpy(expected[receivedScan(layout[i].scan)], layout[i].expected,
               sizeof(layout[i].expected));
    if (pageNumbers[activePage] == 437)
        for (i = 0; i < LENGTH(differences437); i++)
            expected[differences437[i].scan][differences437[i].column]
                = differences437[i].expected;

    ok = 1;
    for (scan = 1; scan < SCAN_COUNT; scan++)
        for (column = 0; column < COLUMN_COUNT; column++)
            ok &= compare("", scan, columns[column],
                          pressKey(scan, columns[column], 0),
                          expected[scan][column]);
    return ok;
}

static int testCombinations(void)
{
    int i, ok;
    Combination *test;

    ok = 1;
    for (i = 0; i < LENGTH(combinations); i++) {
        test = &combinations[i];
        ok &= compare("", test->scan, test->modifiers,
                      pressKey(test->scan, test->modifiers, 0),
                      test->expected);
    }
    return ok;
}

static Word accentAlone(int accent)
{
    switch (accent) {
    case CIRCUMFLEX: return '^';
    case DIARESIS:   return 0xF9;       /* point median : pas de trema seul */
    case GRAVE:      return '`';
    default:         return '~';
    }
}

static int testAccents(void)
{
    int i, ok, refused;
    Word found, expected;
    Accent *test;

    ok = 1;
    for (i = 0; i < LENGTH(accents); i++) {
        test = &accents[i];
        expected = test->expected[activePage];
        found = pressKey(test->scan, test->modifiers, test->accent);
        refused = expected == 0;
        if (refused)                    /* la lettre suit, normalement */
            expected = pressKey(test->scan, test->modifiers, 0);
        ok &= compare("accent puis ", test->scan, test->modifiers,
                      found, expected);
        pressKey(test->scan, test->modifiers, test->accent);
        ok &= compare("accent seul, ", test->scan, test->modifiers,
                      typedError, refused ? accentAlone(test->accent) : 0);
        ok &= beeped == refused;
    }
    return ok;
}

/* ----- La table des touches --------------------------------------------- */

static void showLayout(void)
{
    static char *names[COLUMN_COUNT] = {
        "Seule", "Maj", "Verr", "Verr+Maj", "Option", "Maj+Opt"
    };
    int i, column;
    Word found;

    printf("\nCode");
    for (column = 0; column < COLUMN_COUNT; column++)
        printf("  %-9s", names[column]);
    printf("\n");
    for (i = 0; i < LENGTH(layout); i++) {
        printf("%4d", receivedScan(layout[i].scan));
        for (column = 0; column < COLUMN_COUNT; column++) {
            found = pressKey(receivedScan(layout[i].scan), columns[column], 0);
            if (found == BIOS)
                printf("  %-9s", ".");
            else if (found & DEAD)
                printf("  %c %-7s", accentAlone(found & 0xFF), "morte");
            else
                printf("  %-9c", found);
        }
        printf("\n");
    }
}

static void usage(void)
{
    printf("VERIF [/N] [/T] FICHIER\n\n"
           "  /N  les touches @ et < ne sont pas echangees (FRMACN.SYS)\n"
           "  /T  affiche la table des touches, en page de codes 850\n");
    exit(1);
}

int main(int argc, char **argv)
{
    char *name, title[60];
    int  i, table;

    name = NULL;
    table = 0;
    for (i = 1; i < argc; i++)
        if (stricmp(argv[i], "/N") == 0)
            swapped = 0;
        else if (stricmp(argv[i], "/T") == 0)
            table = 1;
        else if (argv[i][0] == '/' || name != NULL)
            usage();
        else
            name = argv[i];
    if (name == NULL)
        usage();

    printf("%s\n", name);
    loadFile(name);
    checkStructure();
    for (activePage = 0; activePage < PAGE_COUNT; activePage++) {
        sprintf(title, "Page %u : toutes les touches",
                pageNumbers[activePage]);
        result(title, testLayout());
        sprintf(title, "Page %u : Alt et Ctrl", pageNumbers[activePage]);
        result(title, testCombinations());
        sprintf(title, "Page %u : accents", pageNumbers[activePage]);
        result(title, testAccents());
    }
    activePage = 0;
    if (table)
        showLayout();
    printf("\n");
    return failures != 0;
}
