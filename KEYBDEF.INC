; KEYBDEF.INC - de quoi decrire un clavier pour KEYB de MS-DOS.
;
; Le format et les noms des commandes viennent des sources de MS-DOS 4.0
; (KEYBSHAR.INC et KEYBMAC.INC, (c) 1988 Microsoft, licence MIT).
; Les longueurs et les nombres de touches sont calcules par les macros.

; ----------------------------------------------------------------------
; Types de clavier
; ----------------------------------------------------------------------
XT_KB           EQU     4000h
AT_KB           EQU     2000h
G_KB            EQU     1000h           ; clavier etendu, 101 ou 102 touches
P12_KB          EQU     0400h
ALL_KB          EQU     G_KB + P12_KB + AT_KB + XT_KB

; ----------------------------------------------------------------------
; Drapeaux que la logique peut tester : numero du drapeau dans l'octet
; haut, bit a tester dans l'octet bas
; ----------------------------------------------------------------------
CAPS_STATE      EQU     0040h           ; Verr. Maj
NUM_STATE       EQU     0020h           ; Verr. Num
ALT_SHIFT       EQU     0008h           ; une touche Alt, vue par le BIOS
R_ALT_SHIFT     EQU     0308h           ; Alt droite
LC_E0           EQU     0302h           ; code precede de E0h
EITHER_SHIFT    EQU     0480h
EITHER_CTL      EQU     0440h
EITHER_ALT      EQU     0420h
GRAVE           EQU     0540h           ; touches mortes en attente
DIARESIS        EQU     0520h
CIRCUMFLEX      EQU     0510h
TILDE           EQU     0504h

; ----------------------------------------------------------------------
; Etats : chaque table de touches appartient a un etat. Les numeros sont
; ceux de Microsoft ; KEYB traite a part les seuls etats DEAD_xxx.
; ----------------------------------------------------------------------
DEAD_LOWER       EQU    1
DEAD_UPPER       EQU    2
ALPHA_LOWER      EQU    3
ALPHA_UPPER      EQU    4
NON_ALPHA_LOWER  EQU    5
NON_ALPHA_UPPER  EQU    6
THIRD_SHIFT      EQU    7
GRAVE_LOWER      EQU    11
GRAVE_UPPER      EQU    12
GRAVE_SPACE      EQU    13
DIARESIS_LOWER   EQU    14
DIARESIS_UPPER   EQU    15
DIARESIS_SPACE   EQU    16
CIRCUMFLEX_LOWER EQU    17
CIRCUMFLEX_UPPER EQU    18
CIRCUMFLEX_SPACE EQU    19
DEAD_THIRD       EQU    24
FOURTH_SHIFT     EQU    29
TILDE_LOWER      EQU    31
TILDE_UPPER      EQU    32
TILDE_SPACE      EQU    33
ALT_CASE         EQU    34
CTRL_CASE        EQU    35
NUMERIC_PAD      EQU    36

; ----------------------------------------------------------------------
; Logique d'etat : le petit programme que KEYB execute a chaque touche
; ----------------------------------------------------------------------
EXIT_IF_FOUND   EQU     80h             ; s'arreter des qu'une table a la touche

testFlag MACRO  command, flag, negate
        IFB     <negate>
        DB      command + HIGH (flag)
        ELSEIFIDNI <negate>, <NOT>
        DB      command + 8 + HIGH (flag)
        ELSE
        .ERR    <NOT attendu>
        ENDIF
        DB      LOW (flag)
ENDM

IFF     MACRO   flag, negate
        testFlag 00h, flag, negate
ENDM

ANDF    MACRO   flag, negate
        testFlag 10h, flag, negate
ENDM

ELSEF   MACRO
        DB      20h
ENDM

ENDIFF  MACRO
        DB      30h
ENDM

XLATT   MACRO   state                   ; chercher la touche dans cet etat
        DB      40h, state
ENDM

LOGIC_OPTION MACRO value
        DB      50h, value
ENDM

SET_FLAG MACRO  state                   ; chercher une touche morte
        DB      60h, state
ENDM

PUT_ERROR_CHAR MACRO state              ; taper le caractere d'erreur
        DB      70h, state
ENDM

IFKBD   MACRO   keyboards
        DB      80h
        DW      keyboards
ENDM

KGOTO   MACRO   target
        DB      90h
        DW      target - $ - 2
ENDM

EXIT_STATE_LOGIC MACRO
        DB      92h
        DW      0
ENDM

BEEP    MACRO
        DB      0A0h
ENDM

RESET_NLS MACRO                         ; oublier la touche morte
        DB      0B0h
ENDM

; ----------------------------------------------------------------------
; Tables de touches
;
;       beginSection 850
;       beginKeys THIRD_SHIFT           ; caracteres
;       key     K_5, '{'
;       endKeys
;       endSection
; ----------------------------------------------------------------------
ALL_CODE_PAGES  EQU     -1

; Options de beginKeys
CHARACTERS      EQU     0C0h            ; un caractere par touche
ACCENTED        EQU     0E0h            ; idem, sans code de touche
CHARS_AND_SCANS EQU     040h            ; un caractere et un code de touche

NOTHING         EQU     -1              ; la touche ne tape rien

sectionNumber = 0
stateNumber   = 0

; Chaque bloc a un numero, qui rend ses etiquettes uniques : stateEnd12...
; La macro qui recoit "%stateNumber" le voit comme un texte ; & le colle.
putLabel MACRO  name, number
name&number LABEL BYTE
ENDM

putLength MACRO name, number            ; d'ici jusqu'a l'etiquette
        DW      name&number - $
ENDM

putCount MACRO  directive, name, number, bytes  ; nombre de touches
        directive (name&number - firstKey&number) / bytes
ENDM

beginSection MACRO codePage
        sectionNumber = sectionNumber + 1
        putLength sectionEnd, %sectionNumber
        DW      codePage
ENDM

endSection MACRO
        DW      0
        putLabel sectionEnd, %sectionNumber
ENDM

; errorChar : le caractere tape quand l'accent ne va pas sur la lettre
beginKeys MACRO state, options:=<CHARACTERS>, errorChar:=<-1>
        stateNumber = stateNumber + 1
        IF      (options) EQ CHARS_AND_SCANS
        entrySize = 3
        ELSE
        entrySize = 2
        ENDIF
        putLength stateEnd, %stateNumber
        DB      state
        DW      ALL_KB
        DW      errorChar
        putLength tableEnd, %stateNumber
        DB      options
        putCount DB, tableEnd, %stateNumber, %entrySize
        putLabel firstKey, %stateNumber
ENDM

endKeys MACRO
        putLabel tableEnd, %stateNumber
        DW      0                       ; une seule table par etat
        putLabel stateEnd, %stateNumber
        entrySize = 0
ENDM

key     MACRO   scan, character, newScan
        IFB     <newScan>
        .ERRE   entrySize EQ 2, <key : il manque le code de touche>
        DB      scan, character
        ELSE
        .ERRE   entrySize EQ 3, <key : code de touche en trop>
        DB      scan, character, newScan
        ENDIF
ENDM

beginDeadKeys MACRO state
        stateNumber = stateNumber + 1
        entrySize = 0
        putLength stateEnd, %stateNumber
        DB      state
        DW      ALL_KB
        DW      -1
        putCount DW, stateEnd, %stateNumber, 3
        putLabel firstKey, %stateNumber
ENDM

deadKey MACRO   scan, flag
        DB      scan, HIGH (flag), LOW (flag)
ENDM

endDeadKeys MACRO
        putLabel stateEnd, %stateNumber
ENDM
