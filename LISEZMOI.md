# TwilightOfTime

Mod pour **Ship of Harkinian** (Ocarina of Time sur PC), fait avec [SohModder](https://github.com/mguillet443/SohModder).

## Pour commencer (une seule fois)

1. Installe Ship of Harkinian et lance-le une fois avec **ta** ROM : il crée `oot.o2r`.
2. Récupère SohModder : `git clone https://github.com/mguillet443/SohModder.git`, puis lance `SohModder.sh` (Linux)
   ou `SohModder.bat` (Windows).
3. Récupère ce mod : `git clone <adresse de ce dépôt>`.
4. Dans SohModder : **Ouvrir un mod…** → choisis le dossier `TwilightOfTime`.
   La première fois, SohModder te demande où est ton Ship of Harkinian : c'est enregistré dans
   `sohmod.local.toml`, propre à ton PC (jamais envoyé sur git).

## Travailler à deux

- **Avant de commencer** : `git pull` (récupère le travail de l'autre).
- **Quand tu as fini un morceau** : `git add -A`, `git commit -m "ce que j'ai fait"`, `git push`.
- Mettez-vous d'accord sur **qui touche quoi** (un lieu, un personnage, une musique…) : deux personnes qui
  modifient le même fichier Blender (`.blend`) en même temps, git ne sait pas les mélanger.
- Les textes (`textes/*.txt`), scripts (`.cpp`), quêtes, réglages (`.json`) se fusionnent bien.
- Ce qui n'est PAS partagé (chacun le refait tout seul avec sa propre ROM) : `original/`, les textures du jeu
  extraites pour Blender, le fichier `.o2r` fabriqué. SohModder les recrée tout seul.
- Pour jouer : SohModder → **Fabriquer et jouer** (F5).

## Scripts, personnages créés, code des objets

Ces parties sont du code C++ compilé dans SoH : chacun doit avoir les sources de SoH et recompiler
(onglet Scripts). Le reste du mod (textures, textes, modèles, lieux, sons, musiques…) marche sans.
