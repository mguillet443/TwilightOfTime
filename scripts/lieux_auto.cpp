// ============================================================================
//  FICHIER GÉNÉRÉ PAR SOHMODDER (onglet « Mes lieux ») : NE PAS MODIFIER À LA MAIN.
//
//  SoH n'a pas de base de données de scènes : gSceneTable et gEntranceTable ont une taille fixe. Pour avoir autant de
//  lieux que tu veux, ce fichier « aiguille » les lieux du mod :
//    - un lieu est dans un « casier » (une des scènes de test du jeu, inutilisées) : on y écrit le nom de la scène à charger
//      (gSceneTable[casier].sceneFile.fileName, lu par OTRPlay_SpawnScene) ;
//    - les sorties d'un lieu contiennent un « jeton » : un numéro d'entrée valide du jeu qui n'est jamais utilisé tel
//      quel. Pendant le fondu, on le remplace par l'entrée d'aiguillage, qu'on fait pointer vers (casier, départ).
// ============================================================================
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/game-interactor/GameInteractor_Hooks.h"
#include "soh/ShipInit.hpp"

#include <libultraship/libultraship.h>
#include <nlohmann/json.hpp>

#include <cstring>
#include <filesystem>
#include <fstream>

extern "C" {
#include "functions.h"
#include "macros.h"
#include "variables.h"
extern PlayState* gPlayState;
}

// ---- ces numéros ne sont pas devinés : si SoH change, la compilation s'arrête ici avec un message clair
static_assert(SCENE_SASATEST < SCENE_ID_MAX, "Le casier SCENE_SASATEST n'existe plus dans cette version de SoH");
static_assert(SCENE_TESTROOM < SCENE_ID_MAX, "Le casier SCENE_TESTROOM n'existe plus dans cette version de SoH");
// l'entrée d'aiguillage : 4 entrées de suite (une par « couche » de scène : enfant/adulte, jour/nuit)
static const int ENTREE_AIGUILLAGE = ENTR_TEST01_0;
static_assert(ENTR_TEST01_0_3 == ENTR_TEST01_0 + 3, "Le groupe d'entrées d'aiguillage n'a plus 4 entrées de suite");
// les jetons doivent être des numéros d'entrée valides (< ENTR_MAX), avant les entrées spéciales « retour » (grottes...)
static const int JETON_BASE = 0x5C0;
static_assert(JETON_BASE + 64 < ENTR_MAX, "Les jetons sortent de la table des entrées");
static_assert(JETON_BASE + 64 < ENTR_RETURN_YOUSEI_IZUMI_YOKO, "Les jetons empiètent sur les entrées « retour »");

struct DefLieu {
    const char* nom;      // identifiant dans le projet
    const char* fichier;  // nom de la scène : scenes/shared/<fichier>/<fichier>
    int casier;           // SCENE_xxx dans lequel il est chargé
    int cles;             // case de gSaveContext.mapIndex (compteur de petites clés / grosse clé du donjon), -1 = aucune
};

struct Route {
    int contexte;  // lieu de départ (0, 1, 2...) ou 1000 + SCENE_xxx pour une porte du jeu d'origine
    int jeton;     // numéro mis dans la liste des sorties
    int lieu;      // lieu d'arrivée
    int entree;    // numéro de l'entrée dans ce lieu (= départ de Link)
};

static const DefLieu gLieux[] = {
    { "maison_de_link_exterieur", "sohmod_maison_de_link_exterieur", SCENE_TESTROOM, -1 },
    { "village_de_toal", "sohmod_village_de_toal", SCENE_SASATEST, -1 },
};
static const int gNbLieux = sizeof(gLieux) / sizeof(gLieux[0]);

static const Route gRoutes[] = {
    { 1, 0x5C0, 0, 0 },  // village_de_toal : Sortie 1
};
static const int gNbRoutes = sizeof(gRoutes) / sizeof(gRoutes[0]);

static int sLieuDansScene[SCENE_ID_MAX]; // quel lieu est chargé dans chaque casier (-1 = aucun)

static void Aiguiller(int lieu, int entree) {
    if (lieu < 0 || lieu >= gNbLieux) {
        return;
    }
    const DefLieu& l = gLieux[lieu];
    gSceneTable[l.casier].sceneFile.fileName = const_cast<char*>(l.fichier);
    gSceneTable[l.casier].config = SDC_DEFAULT;
    for (int i = 0; i < 4; i++) {
        gEntranceTable[ENTREE_AIGUILLAGE + i].scene = l.casier;
        gEntranceTable[ENTREE_AIGUILLAGE + i].spawn = entree;
    }
    sLieuDansScene[l.casier] = lieu;
    SPDLOG_INFO("[SohModder] aiguillage vers le lieu {} (entrée {})", l.nom, entree);
}

static int ContexteActuel(PlayState* play) {
    int s = play->sceneNum;
    if (s >= 0 && s < SCENE_ID_MAX && sLieuDansScene[s] >= 0) {
        return sLieuDansScene[s];
    }
    return 1000 + s;
}

// ---- fonctions exportées pour les autres scripts générés (quêtes, ennemis, chants d'ocarina...) : « Link est dans TON lieu ? »
// Un lieu du mod n'a pas de numéro de scène à lui (il occupe un casier) : on donne son identifiant (le « slug »).
extern "C" const char* SohMod_LieuDeScene(int sceneNum) {
    if (sceneNum >= 0 && sceneNum < SCENE_ID_MAX && sLieuDansScene[sceneNum] >= 0) {
        return gLieux[sLieuDansScene[sceneNum]].nom;
    }
    return "";
}

// identifiant du lieu du mod où est Link en ce moment, "" s'il est dans un lieu du jeu d'origine
extern "C" const char* SohMod_LieuActuel() {
    return gPlayState != nullptr ? SohMod_LieuDeScene(gPlayState->sceneNum) : "";
}

// numéro d'entrée à donner au jeu (nextEntranceIndex) pour aller dans ce lieu, au départ de Link n° `depart` ; -1 si inconnu
extern "C" int SohMod_EntreeLieu(const char* slug, int depart) {
    for (int i = 0; i < gNbLieux; i++) {
        if (slug != nullptr && strcmp(slug, gLieux[i].nom) == 0) {
            Aiguiller(i, depart);
            return ENTREE_AIGUILLAGE;
        }
    }
    return -1;
}

static void ChaqueImage() {
    PlayState* play = gPlayState;
    if (play == nullptr || play->transitionTrigger != TRANS_TRIGGER_START) {
        return;
    }
    int ctx = ContexteActuel(play);
    for (int i = 0; i < gNbRoutes; i++) {
        if (gRoutes[i].contexte == ctx && gRoutes[i].jeton == play->nextEntranceIndex) {
            Aiguiller(gRoutes[i].lieu, gRoutes[i].entree);
            play->nextEntranceIndex = ENTREE_AIGUILLAGE;
            return;
        }
    }
}

// « Tester ce lieu » dans SohModder : <dossier de SoH>/sohmod_lieu.json = {"lieu": "village", "entree": 0}
// puis lancement en debug avec l'entrée d'aiguillage.
static void LireDemarrage(void* gameState) {
    static bool fait = false;
    if (fait) {
        return;
    }
    fait = true;
    std::string chemin = Ship::Context::LocateFileAcrossAppDirs("sohmod_lieu.json");
    if (!std::filesystem::exists(chemin)) {
        return;
    }
    try {
        std::ifstream f(chemin);
        nlohmann::json cfg = nlohmann::json::parse(f);
        std::string nom = cfg.value("lieu", "");
        for (int i = 0; i < gNbLieux; i++) {
            if (nom == gLieux[i].nom) {
                Aiguiller(i, cfg.value("entree", 0));
            }
        }
    } catch (const std::exception& e) {
        SPDLOG_ERROR("[SohModder] sohmod_lieu.json illisible : {}", e.what());
    }
}

// Donjons de mod : le jeu compte les clés dans dungeonKeys[mapIndex] et ne règle mapIndex que dans ses propres scènes.
// Dans un casier de test il garderait l'ancienne valeur (celle de la forêt, du Temple du Feu...) : on le règle nous-mêmes.
static void ReglerCles(int16_t sceneNum) {
    if (sceneNum < 0 || sceneNum >= SCENE_ID_MAX || sLieuDansScene[sceneNum] < 0) {
        return;
    }
    int cases = gLieux[sLieuDansScene[sceneNum]].cles;
    if (cases >= 0) {
        gSaveContext.mapIndex = cases;
    }
}

static void EnregistrerLieux() {
    for (int i = 0; i < SCENE_ID_MAX; i++) {
        sLieuDansScene[i] = -1;
    }
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnGameFrameUpdate>(ChaqueImage);
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnSceneInit>(ReglerCles);
    GameInteractor::Instance->RegisterGameHook<GameInteractor::OnZTitleUpdate>(LireDemarrage);
}
static RegisterShipInitFunc initLieux(EnregistrerLieux);
