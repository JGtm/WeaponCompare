# Weapon Compare

![Weapon Compare: is this gun better than yours?](docs/poster.jpg)

**Is this gun better than yours?** The game's own weapon card now tells you. Story mode only.

- **In gun shops,** the weapon on sale is compared with one you own, before you buy it.
- **In the weapon wheel,** the selected weapon is compared with another one you carry.
- **On the game's card, in the game's style:** blue with an arrow up is better, red with an arrow down is worse, nothing is equal.
- **Parts count:** compare your weapon as you built it, or both weapons as sold.

*[Version française](README.fr.md)*

> **Your feedback is very welcome.** Tell me what works, what is wrong or unclear, and what you would like
> to see: [open an issue](https://github.com/JGtm/WeaponCompare/issues). See [what helps](#feedback).

![In the weapon wheel, the Convict Kalinga .50 is compared with the Duke 1922: better damage, handling and range, less accuracy](docs/wheel.jpg)

## How to use it

Look at a weapon: the four ratings (damage, accuracy, handling, range) show the difference with a weapon **from the same shelf of the gun shop**. A line above the card
says which one: "Compared to: Duke 1922 (1/3)".

| Where | Compared with | Controller | Keyboard | What it does |
|---|---|---|---|---|
| Gun shop, and the card of your own weapons at the trunk or a locker | Every weapon you own: those you carry first, then those in the trunk | LB | Tab | Next weapon to compare with |
| | | RB | Q | With its parts, as sold, or no comparison |
| Weapon wheel | Only the weapons you carry | L3 | G | Next weapon to compare with |

- Unless you choose, you compare with the weapon in your hand, or the first from the same shelf.
- The shelves are the game's own: the taser goes with the pistols, and assault rifles are apart from tactical rifles. Nothing of yours on that shelf: you compare
  with a weapon of the same type, such as an assault rifle for a tactical rifle.
- In the wheel, the weapon in your hand is compared with nothing.
- No other weapon of the same shelf or type: the game's card stays as it is.
- At the workshop, trying a part keeps the game's own green and red.

![In a gun shop, with the two commands above the card](docs/shop.jpg)

## Good to know

- **Tried in game** with Lucia, a controller and the game in French, at the gun shop and in the wheel. **Not tried in game yet:** the keys Tab, Q and G, and a PlayStation
  controller. Your reports on these help the most.
- The lines are in French when the game is in French, and in English in all other languages.
- Weapons have the name the game shows on its card.
- The second page of the card (magazine) is not compared.
- Nothing is written in your save and the game files are not modified. You can remove the mod at any time.

## Install

Needs GTA VI 1.0.2.1 with VODKA and [VISE](https://github.com/letilav0/VISE) (this version was played with VISE 1.2.1).

Download the zip from the [releases](https://github.com/JGtm/WeaponCompare/releases). With the game closed, copy its `plugins` and `scripts` folders
next to `vodka.exe`. The script shows the game's own pictures of the buttons; without it, the mod draws plain ones.

To remove it, delete `weapon_compare.asi`, `weapon_compare.log` and `WeaponCompare.ini` from the `plugins` folder, and `weapon_compare.luau` from the
`scripts` folder.

## Settings

The mod creates `plugins\WeaponCompare.ini` when you press RB. Its `[WeaponCompare]` section is read when the game starts:

| Setting | Default | What it does |
|---|---|---|
| `mode` | `1` | `1` with its parts, `2` as sold, `3` no comparison (RB changes it) |
| `button` | `rb` | `lb` swaps the two buttons |
| `key`, `key_weapon`, `key_wheel` | `q`, `tab`, `g` | Keys for the way to compare, the other weapon, and the other weapon in the wheel: a letter, a digit or `tab` |
| `prompt_x`, `prompt_y` | above the card | Place of the lines on screen, in percent: right end and middle |

## Feedback

[Open an issue](https://github.com/JGtm/WeaponCompare/issues), or leave a comment where you found the mod. An opinion is enough. For a problem, these help:

- what you were looking at (shop, wheel, trunk), and a screenshot if you can;
- the versions of the game and of VISE, and the language of the game;
- the file `plugins\weapon_compare.log`, copied before you start the game again: it starts over each time.

## How it works

The game's card already knows how to draw a difference: the workshop uses it when you try a part. The mod fills in the same fields where the game leaves
them empty. The ratings come from the game itself: the weapon, plus each part fitted to it.

If the game's code is not the one the mod knows (another version of the game), VISE refuses the change and the mod stays off. The log says so.

## Build

Visual Studio 2022 or its Build Tools (x64): `src\build.bat`. `package.ps1` builds the mod and makes the zip. `test\essai.bat` builds the plugin, then checks it
outside the game (`set SANS_NOMS=1` first to check it without the function that gives the names).

MIT license. `src\vise.h` comes from VISE: see [THIRD-PARTY.txt](THIRD-PARTY.txt). Fan-made, not affiliated with Rockstar Games or Take-Two Interactive.
