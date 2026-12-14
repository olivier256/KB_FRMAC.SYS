FRMAC.SYS - clavier AZERTY Mac pour KEYB (MS-DOS 6.22)
=======================================================

Fichiers
--------
FRMAC.SYS    a utiliser en premier (touches @# et <> echangees, cas
             habituel des Mac ISO sous QEMU/UTM)
FRMACN.SYS   meme table sans echange, si @ et < sortent inverses
FRMAC.ASM    source (derive de KDFNOW.ASM et KDFFR189.ASM, MS-DOS 4.0, MIT)
INC\         includes de MS-DOS 4.0 (KEYBMAC.INC legerement adapte)
VERIF.PY     verification de structure et simulation des touches

Installation
------------
1. Copier FRMAC.SYS dans C:\DOS.
2. Remplacer la ligne KEYB actuelle (AUTOEXEC.BAT ou INSTALL= dans
   CONFIG.SYS) par :

     KEYB FR,850,C:\DOS\FRMAC.SYS /ID:189

3. Dans Karabiner-Elements, desactiver pour UTM toute regle qui
   transforme le clavier Mac en clavier PC (rangee du haut, < >, etc.).
   Sinon les touches seraient converties deux fois. Les regles de
   navigation (fleches, Cmd+C/V pour Word) peuvent rester.

Test rapide : taper @ # < > & e accent aigu ( paragraphe e grave ! c cedille
a grave ) - $ * u grave % = + , ? ; . : / puis ^e, Maj+^i, `a, Option+n n.
Si KEYB repond que le fichier de definition est non valide, me le signaler :
le format est celui de MS-DOS 4.0 et n'a pas encore ete essaye sur un KEYB 6.22.

Correspondance
--------------
Niveaux 1 et 2 : legendes du clavier Mac (& e " ' ( paragraphe e ! c a ) -,
  $ *, u %, ` (morte) et livre, @ #, < >, , ? ; . : / = +).
Verr. Maj : majuscules, et E aigu, E grave, C cedille, A grave, U grave
  sur leurs touches (au lieu des chiffres).
Option droite : { } e-trema guillemet-ouvrant ! renverse C-cedille pied-de-mouche
  o-barre ae e-circ i-circ o-ordinal f-crosse non micro eszett copyright
  marque-deposee division, et tilde mort (Option+N).
Maj + Option droite : [ ] | \ guillemet-fermant O-barre AE cent ? renverse
  plus-ou-moins.
Option gauche : reste la touche Alt (menus de Word).
Touches mortes : ^ et trema, accent grave, tilde.

Limites
-------
- Les caracteres absents de la page 850 (euro, oe, points de suspension,
  tirets longs, differents, etc.) ne sont pas disponibles.
- Une combinaison Option droite non definie se comporte comme Alt+touche.

Reassemblage
------------
Borland Turbo Assembler (2.0 ou plus) :
  tasm /iINC FRMAC.ASM
  tlink /t FRMAC.OBJ
  ren FRMAC.COM FRMAC.SYS

  tasm /iINC /dMAC_SWAP=0 FRMAC.ASM,FRMACN.OBJ
  tlink /t FRMACN.OBJ
  ren FRMACN.COM FRMACN.SYS

TLINK peut afficher un avertissement sans consequence ; le fichier .COM
produit doit faire 1157 octets et commencer par l'octet FF suivi de "KEYB".

MASM 5.1 : masm /IINC FRMAC;  link FRMAC;  exe2bin FRMAC FRMAC.SYS
JWasm    : jwasm -bin -Iinc -Fo=FRMAC.SYS FRMAC.ASM

Le source est assemble a l'origine 100h (format .COM) et tous les pointeurs
internes sont relatifs a FILE_START, d'ou un resultat identique avec chaque
outil. Dans INC\KEYBMAC.INC, les macros OPTION et GOTO de Microsoft sont
renommees KOPTION et KGOTO (GOTO est un mot reserve de TASM, OPTION de MASM 6).
