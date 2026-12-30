; FRMAC.ASM - clavier AZERTY Apple (Mac francais) pour KEYB de MS-DOS.
;
; Derive de KDFNOW.ASM et KDFFR189.ASM (sources de MS-DOS 4.0,
; (c) Microsoft, licence MIT).
;
; Ce fichier ne contient aucune instruction : ce sont des donnees que KEYB
; charge et interprete. LINK /TINY en fait un .COM, d'ou l'origine 100h ;
; les adresses ecrites dans le fichier partent de fileStart.
;
; Couches :
;   normal, Maj          : ce qui est grave sur les touches du Mac
;   Option droite        : troisieme niveau du Mac
;   Maj + Option droite  : quatrieme niveau
;   Option gauche        : reste Alt (menus)
;   Verr. Maj            : majuscules, y compris accentuees sur la rangee
;                          du haut (au lieu des chiffres), comme sur le Mac

        INCLUDE KEYBDEF.INC

; ----------------------------------------------------------------------
; Les touches, nommees d'apres le clavier du Mac
; ----------------------------------------------------------------------

; Un Mac europeen echange deux touches : celle a gauche du 1 et celle a
; cote de Maj gauche. Selon l'emulateur, DOS les recoit echangees (MAC_SWAP
; a 1) ou non (0). Le MAKEFILE fabrique les deux versions.
IFNDEF  MAC_SWAP
MAC_SWAP        EQU     1
ENDIF

IF      MAC_SWAP
K_AT            EQU     86              ; @ #
K_LESS          EQU     41              ; < >
ELSE
K_AT            EQU     41
K_LESS          EQU     86
ENDIF

K_1             EQU     2               ; & 1
K_2             EQU     3               ; e aigu, 2
K_3             EQU     4               ; " 3
K_4             EQU     5               ; ' 4
K_5             EQU     6               ; ( 5
K_6             EQU     7               ; paragraphe, 6
K_7             EQU     8               ; e grave, 7
K_8             EQU     9               ; ! 8
K_9             EQU     10              ; c cedille, 9
K_0             EQU     11              ; a grave, 0
K_PAREN         EQU     12              ; ) degre
K_MINUS         EQU     13              ; - _

K_A             EQU     16
K_Z             EQU     17
K_E             EQU     18
K_R             EQU     19
K_Y             EQU     21
K_U             EQU     22
K_I             EQU     23
K_O             EQU     24
K_CIRCUMFLEX    EQU     26              ; circonflexe, trema
K_DOLLAR        EQU     27              ; $ *

K_Q             EQU     30
K_F             EQU     33
K_L             EQU     38
K_M             EQU     39
K_PERCENT       EQU     40              ; u grave, %
K_GRAVE         EQU     43              ; accent grave, livre

K_W             EQU     44
K_C             EQU     46
K_B             EQU     48
K_N             EQU     49
K_COMMA         EQU     50              ; , ?    (M sur un clavier americain)
K_SEMICOLON     EQU     51              ; ; .
K_COLON         EQU     52              ; : /
K_EQUAL         EQU     53              ; = +
K_SPACE         EQU     57

DOT             EQU     249             ; tient lieu de trema seul

CODE    SEGMENT PUBLIC 'CODE'
        ASSUME  CS:CODE, DS:CODE
        ORG     100h

; ----------------------------------------------------------------------
; En-tete du fichier
; ----------------------------------------------------------------------
fileStart:
        DB      0FFh, 'KEYB   '
        DB      8 DUP (0)
        DW      commonEnd - common      ; place a reserver pour les tables
        DW      page850End - page850    ; propres a une page : la plus longue
        DW      logicEnd - logic
        DW      0
        DW      1                       ; nombre de numeros de clavier
        DW      1                       ; nombre de langues
        DB      'FR'
        DD      language - fileStart
        DW      189
        DD      language - fileStart

language:
        DB      'FR'
        DW      189
        DD      logic - fileStart
        DB      1                       ; nombre de numeros de clavier
        DB      2                       ; nombre de pages de codes
        DW      437
        DD      page437 - fileStart
        DW      850
        DD      page850 - fileStart

; ----------------------------------------------------------------------
; Logique d'etat
; ----------------------------------------------------------------------

; Un accent est en attente : le poser sur la touche frappee, ou le taper
; seul avec un bip si elle ne l'accepte pas.
applyAccent MACRO accent
        LOCAL   notPending
        IFF     accent, NOT
                KGOTO   notPending
        ENDIFF
        RESET_NLS
        IFF     R_ALT_SHIFT, NOT
                XLATT   accent&_SPACE
        ENDIFF
        IFF     EITHER_CTL, NOT
        ANDF    EITHER_ALT, NOT
                IFF     EITHER_SHIFT
                        IFF     CAPS_STATE
                                XLATT   accent&_LOWER
                        ELSEF
                                XLATT   accent&_UPPER
                        ENDIFF
                ELSEF
                        IFF     CAPS_STATE
                                XLATT   accent&_UPPER
                        ELSEF
                                XLATT   accent&_LOWER
                        ENDIFF
                ENDIFF
        ENDIFF
        PUT_ERROR_CHAR accent&_SPACE
        BEEP
        KGOTO   ordinaryKey
notPending:
ENDM

logic:
        DW      logicEnd - $
        DW      0                       ; Verr. Maj n'est pas Verr. machine

        LOGIC_OPTION EXIT_IF_FOUND

        ; La touche est-elle une touche morte ?
        IFF     EITHER_CTL, NOT
                IFF     EITHER_ALT, NOT
                        IFF     EITHER_SHIFT
                                SET_FLAG DEAD_UPPER
                        ELSEF
                                SET_FLAG DEAD_LOWER
                        ENDIFF
                ELSEF
                        IFF     R_ALT_SHIFT
                        ANDF    EITHER_SHIFT, NOT
                                SET_FLAG DEAD_THIRD
                        ENDIFF
                ENDIFF
        ENDIFF

        applyAccent DIARESIS
        applyAccent GRAVE
        applyAccent CIRCUMFLEX
        applyAccent TILDE

ordinaryKey:
        IFKBD   G_KB + P12_KB           ; le / du pave numerique, qui arrive
        ANDF    LC_E0                   ; avec E0h, n'est pas a traduire
                EXIT_STATE_LOGIC
        ENDIFF

        IFF     EITHER_CTL, NOT
                IFF     ALT_SHIFT
                ANDF    R_ALT_SHIFT, NOT
                        XLATT   ALT_CASE
                ENDIFF
        ELSEF
                IFF     EITHER_ALT, NOT
                        XLATT   CTRL_CASE
                ENDIFF
        ENDIFF

        IFF     EITHER_ALT, NOT
        ANDF    EITHER_CTL, NOT
                IFF     EITHER_SHIFT
                        IFF     NUM_STATE, NOT
                                XLATT   NUMERIC_PAD
                        ENDIFF
                        IFF     CAPS_STATE
                                XLATT   ALPHA_LOWER
                        ELSEF
                                XLATT   ALPHA_UPPER
                        ENDIFF
                        XLATT   NON_ALPHA_UPPER
                ELSEF
                        IFF     NUM_STATE
                                XLATT   NUMERIC_PAD
                        ENDIFF
                        IFF     CAPS_STATE
                                XLATT   ALPHA_UPPER
                                XLATT   CAPS_ACCENT
                        ELSEF
                                XLATT   ALPHA_LOWER
                        ENDIFF
                        XLATT   NON_ALPHA_LOWER
                ENDIFF
        ELSEF
                IFF     EITHER_CTL, NOT
                ANDF    R_ALT_SHIFT
                        IFF     EITHER_SHIFT
                                XLATT   FOURTH_SHIFT
                        ELSEF
                                XLATT   THIRD_SHIFT
                        ENDIFF
                ENDIFF
        ENDIFF

        EXIT_STATE_LOGIC
logicEnd:

CAPS_ACCENT     EQU     38              ; etat ajoute : majuscules accentuees

; ----------------------------------------------------------------------
; Touches communes aux pages de codes 437 et 850.
; Une touche absente des tables garde son sens de clavier americain : c'est
; le cas des lettres qui sont a la meme place en QWERTY.
; ----------------------------------------------------------------------
common:
        beginSection ALL_CODE_PAGES

        beginDeadKeys DEAD_LOWER
        deadKey K_CIRCUMFLEX, CIRCUMFLEX
        deadKey K_GRAVE, GRAVE
        endDeadKeys

        beginDeadKeys DEAD_UPPER
        deadKey K_CIRCUMFLEX, DIARESIS
        endDeadKeys

        beginDeadKeys DEAD_THIRD
        deadKey K_N, TILDE
        endDeadKeys

        ; Alt+lettre : le code de la touche qui porte cette lettre en QWERTY
        beginKeys ALT_CASE, CHARS_AND_SCANS
        key     K_A, 0, 30
        key     K_Z, 0, 44
        key     K_Q, 0, 16
        key     K_M, 0, 50
        key     K_W, 0, 17
        key     K_COMMA, NOTHING, NOTHING
        endKeys

        beginKeys CTRL_CASE, CHARS_AND_SCANS
        key     K_PAREN, NOTHING, NOTHING
        key     K_6, 30, K_6
        key     K_MINUS, 31, K_MINUS
        key     K_A, 'A' - 64, K_A
        key     K_Z, 'Z' - 64, K_Z
        key     K_Q, 'Q' - 64, K_Q
        key     K_M, 'M' - 64, K_M
        key     K_W, 'W' - 64, K_W
        key     K_COMMA, NOTHING, NOTHING
        endKeys

        beginKeys ALPHA_LOWER
        key     K_A, 'a'
        key     K_Z, 'z'
        key     K_Q, 'q'
        key     K_M, 'm'
        key     K_W, 'w'
        endKeys

        beginKeys ALPHA_UPPER
        key     K_A, 'A'
        key     K_Z, 'Z'
        key     K_Q, 'Q'
        key     K_M, 'M'
        key     K_W, 'W'
        endKeys

        beginKeys CAPS_ACCENT
        key     K_2, 90h                ; E aigu
        key     K_9, 80h                ; C cedille
        endKeys

        beginKeys NON_ALPHA_LOWER
        key     K_AT, '@'
        key     K_1, '&'
        key     K_2, 82h                ; e aigu
        key     K_3, '"'
        key     K_4, "'"
        key     K_5, '('
        key     K_7, 8Ah                ; e grave
        key     K_8, '!'
        key     K_9, 87h                ; c cedille
        key     K_0, 85h                ; a grave
        key     K_PAREN, ')'
        key     K_MINUS, '-'
        key     K_DOLLAR, '$'
        key     K_PERCENT, 97h          ; u grave
        key     K_LESS, '<'
        key     K_COMMA, ','
        key     K_SEMICOLON, ';'
        key     K_COLON, ':'
        key     K_EQUAL, '='
        endKeys

        beginKeys NON_ALPHA_UPPER
        key     K_AT, '#'
        key     K_1, '1'
        key     K_2, '2'
        key     K_3, '3'
        key     K_4, '4'
        key     K_5, '5'
        key     K_6, '6'
        key     K_7, '7'
        key     K_8, '8'
        key     K_9, '9'
        key     K_0, '0'
        key     K_PAREN, 0F8h           ; degre
        key     K_MINUS, '_'
        key     K_DOLLAR, '*'
        key     K_PERCENT, '%'
        key     K_GRAVE, 9Ch            ; livre
        key     K_LESS, '>'
        key     K_COMMA, '?'
        key     K_SEMICOLON, '.'
        key     K_COLON, '/'
        key     K_EQUAL, '+'
        endKeys

        beginKeys THIRD_SHIFT
        key     K_2, 89h                ; e trema
        key     K_5, '{'
        key     K_7, 0AEh               ; guillemet ouvrant
        key     K_8, 0ADh               ; ! renverse
        key     K_9, 80h                ; C cedille
        key     K_PAREN, '}'
        key     K_A, 91h                ; ae
        key     K_E, 88h                ; e circonflexe
        key     K_I, 8Ch                ; i circonflexe
        key     K_F, 9Fh                ; florin
        key     K_L, 0AAh               ; negation
        key     K_M, 0E6h               ; micro
        key     K_B, 0E1h               ; eszett
        key     K_COLON, 0F6h           ; division
        key     K_U, 0A7h               ; o ordinal
        endKeys

        beginKeys FOURTH_SHIFT
        key     K_5, '['
        key     K_7, 0AFh               ; guillemet fermant
        key     K_PAREN, ']'
        key     K_A, 92h                ; AE
        key     K_L, '|'
        key     K_COMMA, 0A8h           ; ? renverse
        key     K_COLON, '\'
        key     K_EQUAL, 0F1h           ; plus ou moins
        endKeys

        beginKeys CIRCUMFLEX_LOWER, ACCENTED, '^'
        key     K_A, 83h
        key     K_E, 88h
        key     K_I, 8Ch
        key     K_O, 93h
        key     K_U, 96h
        endKeys

        beginKeys CIRCUMFLEX_SPACE, ACCENTED, '^'
        key     K_SPACE, '^'
        endKeys

        beginKeys DIARESIS_LOWER, ACCENTED, DOT
        key     K_A, 84h
        key     K_E, 89h
        key     K_I, 8Bh
        key     K_O, 94h
        key     K_U, 81h
        key     K_Y, 98h
        endKeys

        beginKeys DIARESIS_UPPER, ACCENTED, DOT
        key     K_A, 8Eh
        key     K_O, 99h
        key     K_U, 9Ah
        endKeys

        beginKeys DIARESIS_SPACE, ACCENTED, DOT
        key     K_SPACE, DOT
        endKeys

        beginKeys GRAVE_LOWER, ACCENTED, '`'
        key     K_A, 85h
        key     K_E, 8Ah
        key     K_I, 8Dh
        key     K_O, 95h
        key     K_U, 97h
        endKeys

        beginKeys GRAVE_SPACE, ACCENTED, '`'
        key     K_SPACE, '`'
        endKeys

        beginKeys TILDE_LOWER, ACCENTED, '~'
        key     K_N, 0A4h
        endKeys

        beginKeys TILDE_UPPER, ACCENTED, '~'
        key     K_N, 0A5h
        endKeys

        beginKeys TILDE_SPACE, ACCENTED, '~'
        key     K_SPACE, '~'
        endKeys

        endSection
commonEnd:

; ----------------------------------------------------------------------
; Page de codes 437 : peu de majuscules accentuees
; ----------------------------------------------------------------------
page437:
        beginSection 437

        beginKeys NON_ALPHA_LOWER
        key     K_6, 15h                ; paragraphe
        endKeys

        beginKeys THIRD_SHIFT
        key     K_6, 14h                ; pied de mouche
        endKeys

        beginKeys FOURTH_SHIFT
        key     K_C, 9Bh                ; cent
        endKeys

        endSection

; ----------------------------------------------------------------------
; Page de codes 850
; ----------------------------------------------------------------------
page850:
        beginSection 850

        beginKeys NON_ALPHA_LOWER
        key     K_6, 0F5h               ; paragraphe
        endKeys

        beginKeys CAPS_ACCENT
        key     K_7, 0D4h               ; E grave
        key     K_0, 0B7h               ; A grave
        key     K_PERCENT, 0EBh         ; U grave
        endKeys

        beginKeys THIRD_SHIFT
        key     K_6, 0F4h               ; pied de mouche
        key     K_0, 9Bh                ; o barre
        key     K_R, 0A9h               ; marque deposee
        key     K_C, 0B8h               ; copyright
        endKeys

        beginKeys FOURTH_SHIFT
        key     K_0, 9Dh                ; O barre
        key     K_C, 0BDh               ; cent
        endKeys

        beginKeys CIRCUMFLEX_UPPER, ACCENTED, '^'
        key     K_A, 0B6h
        key     K_E, 0D2h
        key     K_I, 0D7h
        key     K_O, 0E2h
        key     K_U, 0EAh
        endKeys

        beginKeys DIARESIS_UPPER, ACCENTED, DOT
        key     K_E, 0D3h
        key     K_I, 0D8h
        endKeys

        beginKeys GRAVE_UPPER, ACCENTED, '`'
        key     K_A, 0B7h
        key     K_E, 0D4h
        key     K_I, 0DEh
        key     K_O, 0E3h
        key     K_U, 0EBh
        endKeys

        beginKeys TILDE_LOWER, ACCENTED, '~'
        key     K_A, 0C6h
        key     K_O, 0E4h
        endKeys

        beginKeys TILDE_UPPER, ACCENTED, '~'
        key     K_A, 0C7h
        key     K_O, 0E5h
        endKeys

        endSection
page850End:

        DB      'FRMAC - AZERTY Mac, derive de MS-DOS 4.0 (MIT)', 13, 10, 1Ah

CODE    ENDS
        END     fileStart
