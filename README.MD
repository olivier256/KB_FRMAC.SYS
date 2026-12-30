# KB_FRMAC.SYS

Un clavier AZERTY de Mac pour MS-DOS : dans un émulateur comme UTM, QEMU ou 86Box, chaque touche tape ce qui est gravé dessus.

Ce ne sont pas des pilotes de périphérique : ces fichiers remplacent `KEYBOARD.SYS`, le fichier de données que lit la commande `KEYB` de MS-DOS.

## Installation

Les fichiers prêts à l'emploi sont dans la [dernière release](https://github.com/olivier256/KB_FRMAC.SYS/releases/latest).

| Fichier | À utiliser quand |
|---|---|
| `FRMAC.SYS` | L'émulateur échange les touches `@ #` et `< >`, comme le font les Mac européens |
| `FRMACN.SYS` | Il ne les échange pas |

Si `@` et `<` sont inversés quand vous tapez, prenez l'autre fichier. Copiez-le dans `C:\DOS`.

Dans `CONFIG.SYS` :

```
COUNTRY=033,850,C:\DOS\COUNTRY.SYS
DEVICEHIGH=C:\DOS\DISPLAY.SYS CON=(EGA,,1)
```

Dans `AUTOEXEC.BAT`, à la place de la ligne `KEYB` actuelle :

```
MODE CON CODEPAGE PREPARE=((850) C:\DOS\EGA.CPI)
MODE CON CODEPAGE SELECT=850
LH KEYB FR,,C:\DOS\FRMAC.SYS
```

Si DOS affiche « Impossible de créer la table KEYB en mémoire », retirez `LH`.

Si vous utilisez Karabiner-Elements, désactivez pour l'émulateur toute règle qui transforme le clavier Mac en clavier PC. Sinon, les touches seraient converties deux fois.

## Les touches

| Touches | Résultat |
|---|---|
| Seule, ou avec Maj | Ce qui est gravé sur la touche |
| Verr. Maj | Majuscules, et É È Ç À Ù à la place de é è ç à ù, comme sur un Mac |
| Option droite | `{ }` ë « ¡ Ç ¶ ø æ ê ® º î ƒ ¬ µ © ß ÷ |
| Maj + Option droite | `[ ]` `\|` `\` » Ø Æ ¢ ¿ ± |
| Option gauche | Alt, pour les menus |

Touches mortes : `^`, `¨`, `` ` `` et, avec Option droite + N, `~`.

Les caractères absents de la page de codes, comme € ou œ, ne peuvent pas être tapés. La page de codes 437 fonctionne aussi, avec moins de majuscules accentuées.

## Compilation

Avec MASM 6.0 et Microsoft C 6.0, dans le répertoire des sources :

| Commande | Effet |
|---|---|
| `NMK` | Fabrique tout |
| `NMK TEST` | Vérifie les deux fichiers |
| `NMK INSTALL` | Vérifie les deux fichiers, puis les copie dans `C:\DOS` |
| `NMK INSTALL DEST=D:\` | Les copie ailleurs |
| `NMK CLEAN` | Efface ce qui a été fabriqué |

`NMAKE` convient aussi, mais laisse moins de mémoire au compilateur. Contrairement à `NMAKE`, `NMK` continue après une erreur : lisez la fin de ce qu'il affiche. `NMK INSTALL` est sûr dans les deux cas : il ne copie rien si une vérification échoue.

| Fichier | Contenu |
|---|---|
| `FRMAC.ASM` | Le clavier : disposition, touches mortes, rôle de Maj et d'Option |
| `KEYBDEF.INC` | Les macros qui écrivent le format attendu par `KEYB` |
| `VERIF.C` | Le programme de vérification |
| `INSTALL.BAT` | Utilisé par `NMK INSTALL` |

## Changer une touche

Modifiez sa ligne dans `FRMAC.ASM` :

```asm
        beginKeys THIRD_SHIFT           ; Option droite
        key     K_5, '{'
```

Faites ensuite le même changement dans la table `layout[]` de `VERIF.C`. Cette table est écrite à part exprès : une faute dans l'une des deux apparaît avec `NMK TEST`.

## Vérification

`VERIF` lit un fichier comme le fait `KEYB`, sans l'installer. Il contrôle les longueurs et les adresses, exécute la logique du clavier pour les 127 codes de touche dans les deux pages de codes, et compare le résultat à la disposition attendue. Le code de retour est 0 si tout va bien.

```
C:\>VERIF /T FRMAC.SYS          affiche aussi la table des touches
C:\>VERIF /N FRMACN.SYS         pour la version sans échange
```

## Licence

Dérivé de `KDFNOW.ASM` et `KDFFR189.ASM`, issus des sources de MS-DOS 4.0, (c) Microsoft Corporation, licence MIT.
