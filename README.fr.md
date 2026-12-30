# Weapon Compare

![Weapon Compare](docs/poster.jpg)

**Cette arme est-elle meilleure que celle déjà possédée ?** La fiche d'arme du jeu le dit maintenant. Mode histoire uniquement.

- **À l'armurerie,** l'arme en vente est comparée à une arme déjà possédée, avant l'achat.
- **Dans la roue des armes,** l'arme choisie est comparée à une autre arme portée.
- **Sur la fiche du jeu, dans le style du jeu :** bleu avec une flèche vers le haut, c'est mieux ; rouge avec une flèche vers le bas, c'est moins bien ; rien, c'est égal.
- **Les pièces comptent :** comparer avec l'arme telle qu'elle a été modifiée, ou les deux armes d'origine.

*[English version](README.md)*

> **Tous les retours sont les bienvenus.** Dire ce qui marche, ce qui est faux ou peu clair, et ce qui manque :
> [ouvrir un ticket](https://github.com/JGtm/WeaponCompare/issues). Voir [ce qui aide](#retours).

![Dans la roue des armes, le Kalinga .50 du prisonnier est comparé au Duke 1922 : plus de dégâts, meilleures maniabilité et portée, moins de précision](docs/wheel.fr.jpg)

## Utilisation

Regarder une arme : les quatre notes (dégâts, précision, maniabilité, portée) montrent la différence avec une arme **du même rayon de l'armurerie**. Une ligne au-dessus de
la fiche dit laquelle : « Comparé à : Duke 1922 (1/3) ».

| Endroit | Comparée à | Manette | Clavier | Effet |
|---|---|---|---|---|
| Armurerie, et fiche de ses propres armes au coffre ou aux casiers | Toutes les armes possédées : celles portées d'abord, puis celles du coffre | LB | Tab | Arme suivante à laquelle comparer |
| | | RB | Q | Avec ses pièces, d'origine, ou sans comparaison |
| Roue des armes | Seulement les armes portées | L3 | G | Arme suivante à laquelle comparer |

- Sans choix, la comparaison se fait avec l'arme en main, ou la première du même rayon.
- Les rayons sont ceux du jeu : le taser va avec les pistolets, et les fusils d'assaut sont à part des fusils tactiques. Sans autre arme de ce rayon, la
  comparaison se fait avec une arme du même type, par exemple un fusil d'assaut pour un fusil tactique.
- Dans la roue, l'arme en main n'est comparée à rien.
- Aucune autre arme du même rayon ni du même type : la fiche du jeu ne change pas.
- À l'atelier, une pièce essayée garde le vert et le rouge du jeu.

![À l'armurerie, avec les deux commandes au-dessus de la fiche](docs/shop.fr.jpg)

## À savoir

- **Essayé en jeu** avec Lucia, à la manette et avec le jeu en français, à l'armurerie et dans la roue. **Pas encore essayé en jeu :** les touches Tab, Q et G, et une manette
  PlayStation. Les retours sur ces points aident le plus.
- Les lignes sont en français quand le jeu est en français, et en anglais dans toutes les autres langues.
- Les armes portent le nom que le jeu affiche sur sa fiche.
- La deuxième page de la fiche (chargeur) n'est pas comparée.
- Rien n'est écrit dans la sauvegarde et les fichiers du jeu ne sont pas modifiés. Le mod peut être retiré à tout moment.

## Installation

Il faut GTA VI 1.0.2.1 avec VODKA et [VISE](https://github.com/letilav0/VISE) (cette version a été jouée avec VISE 1.2.1).

Télécharger le zip dans les [versions publiées](https://github.com/JGtm/WeaponCompare/releases). Jeu fermé, copier ses dossiers `plugins` et `scripts` à côté de
`vodka.exe`. Le script montre les images des boutons du jeu ; sans lui, le mod dessine des boutons simples.

Pour le retirer, supprimer `weapon_compare.asi`, `weapon_compare.log` et `WeaponCompare.ini` du dossier `plugins`, et `weapon_compare.luau` du dossier `scripts`.

## Réglages

Le mod crée `plugins\WeaponCompare.ini` au premier appui sur RB. Sa section `[WeaponCompare]` est lue au lancement du jeu :

| Réglage | Par défaut | Effet |
|---|---|---|
| `mode` | `1` | `1` avec ses pièces, `2` d'origine, `3` sans comparaison (RB le change) |
| `button` | `rb` | `lb` échange les deux boutons |
| `key`, `key_weapon`, `key_wheel` | `q`, `tab`, `g` | Touches pour la façon de comparer, l'autre arme, et l'autre arme dans la roue : une lettre, un chiffre ou `tab` |
| `prompt_x`, `prompt_y` | au-dessus de la fiche | Place des lignes à l'écran, en pourcentage : bout droit et milieu |

## Retours

[Ouvrir un ticket](https://github.com/JGtm/WeaponCompare/issues), ou laisser un commentaire sur la page du mod. Un simple avis suffit. Pour un problème, ceci aide :

- ce qui était affiché (armurerie, roue, coffre), avec une capture si possible ;
- les versions du jeu et de VISE, et la langue du jeu ;
- le fichier `plugins\weapon_compare.log`, copié avant de relancer le jeu : il repart de zéro à chaque lancement.

## Fonctionnement

La fiche du jeu sait déjà dessiner une différence : l'atelier s'en sert quand une pièce est essayée. Le mod remplit les mêmes champs là où le jeu les laisse vides.
Les notes viennent du jeu lui-même : l'arme, plus chaque pièce montée dessus.

Si le code du jeu n'est pas celui que le mod connaît (autre version du jeu), VISE refuse la modification et le mod reste inactif. Le journal le dit.

## Compilation

Visual Studio 2022 ou ses Build Tools (x64) : `src\build.bat`. `package.ps1` compile le mod et prépare le zip. `test\essai.bat` compile le plugin, puis le contrôle hors
du jeu (`set SANS_NOMS=1` avant, pour le contrôler sans la fonction qui donne les noms).

Licence MIT. `src\vise.h` vient de VISE : voir [THIRD-PARTY.txt](THIRD-PARTY.txt). Fait par un fan, sans lien avec Rockstar Games ni Take-Two Interactive.
