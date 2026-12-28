// TWDSASMULTI Source Code. If you wish to sample or use this code in general, you must abide by the GPL-3.0 License rules stated on the provided License.txt, which can be found on the TWDSASMULTI Github page.

static const struct
{
    const char* id;
    const char* name;
    int cat;
    const char* mesh;
} k_av[] = {
    {"tw1", "Tower Soldier 1", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Tower_Skin_Master.BP_Human_M_Tower_Skin_Master_C,-"},
    {"tw2", "Tower Soldier 2", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Tower_Skin_Master.BP_Human_M_Tower_Skin_Master_C,-"},
    {"tw3", "Tower Soldier 3", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Tower_Skin_Master.BP_Human_F_Tower_Skin_Master_C,-"},
    {"tw4", "Tower Soldier 4", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Tower_Skin_Master.BP_Human_F_Tower_Skin_Master_C,-"},
    {"te1", "Tower Elite 1", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Tower_SuperElite_Skin.BP_Human_M_Tower_SuperElite_Skin_C,-"},
    {"te2", "Tower Elite 2", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Tower_SuperElite_Skin.BP_Human_M_Tower_SuperElite_Skin_C,-"},
    {"te3", "Tower Elite 3", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Tower_Super_Elite_Skin.BP_Human_F_Tower_Super_Elite_Skin_C,-"},
    {"te4", "Tower Elite 4", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Tower_Super_Elite_Skin.BP_Human_F_Tower_Super_Elite_Skin_C,-"},
    {"tg1", "Tower Grenadier 1", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Tower_Grenadier_F_Skin.BP_Human_F_Tower_Grenadier_F_Skin_C,-"},
    {"tg2", "Tower Grenadier 2", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Tower_Grenadier_F_Skin.BP_Human_F_Tower_Grenadier_F_Skin_C,-"},
    {"tg3", "Tower Grenadier 3", 0,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Tower_Grenadier_F_Skin.BP_Human_F_Tower_Grenadier_F_Skin_C,-"},
    {"tg4", "Eradicator", 0, "/Game/Characters/Human_Male/Eradicator/Meshes/SKM_Eradicator_M.SKM_Eradicator_M"},
    {"rc1", "Reclaimed Soldier 1", 1,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Outsider_Skin_Master.BP_Human_M_Outsider_Skin_Master_C,-"},
    {"rc2", "Reclaimed Soldier 2", 1,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Outsider_Skin_Master.BP_Human_M_Outsider_Skin_Master_C,-"},
    {"rc3", "Reclaimed Soldier 3", 1,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Outsider_Skin_Master.BP_Human_F_Outsider_Skin_Master_C,-"},
    {"rc4", "Reclaimed Soldier 4", 1,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Outsider_Skin_Master.BP_Human_F_Outsider_Skin_Master_C,-"},
    {"re1", "Reclaimed Elite 1", 1,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Outsider_SuperElite_Skin.BP_Human_M_Outsider_SuperElite_Skin_C,-"},
    {"re2", "Reclaimed Elite 2", 1,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Outsider_SuperElite_Skin.BP_Human_M_Outsider_SuperElite_Skin_C,-"},
    {"re3", "Reclaimed Elite 3", 1,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Outsider_Super_Elite_Skin.BP_Human_F_Outsider_Super_Elite_Skin_C,-"},
    {"re4", "Reclaimed Elite 4", 1,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Outsider_Super_Elite_Skin.BP_Human_F_Outsider_Super_Elite_Skin_C,-"},
    {"wm1", "Walker 1", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_M_Skin_Master.BP_Walker_M_Skin_Master_C,-"},
    {"wm2", "Walker 2", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_M_Skin_Master.BP_Walker_M_Skin_Master_C,-"},
    {"wm3", "Walker 3", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_M_Skin_Master.BP_Walker_M_Skin_Master_C,-"},
    {"wm4", "Walker 4", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_M_Skin_Master.BP_Walker_M_Skin_Master_C,-"},
    {"wm5", "Walker 5", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_M_Skin_Master.BP_Walker_M_Skin_Master_C,-"},
    {"wf1", "Walker 6", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_F_Skin_Master.BP_Walker_F_Skin_Master_C,-"},
    {"wf2", "Walker 7", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_F_Skin_Master.BP_Walker_F_Skin_Master_C,-"},
    {"wf3", "Walker 8", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_F_Skin_Master.BP_Walker_F_Skin_Master_C,-"},
    {"wf4", "Walker 9", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_F_Skin_Master.BP_Walker_F_Skin_Master_C,-"},
    {"wxl", "Big Walker", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_M_Skin_DiseasedWalker.BP_Walker_M_Skin_DiseasedWalker_C,-"},
    {"wgt", "Gutted Walker", 2,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Walker/Skins/"
     "BP_Walker_M_Gutsy_Skin.BP_Walker_M_Gutsy_Skin_C,-"},
    {"carter", "Father Carter", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/Map_Master_FQ_Hotel/"
     "BP_Human_M_Father_Carter_Skin.BP_Human_M_Father_Carter_Skin_C,-"},
    {"mama", "Mama", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Mama_Skin.BP_Human_F_Mama_Skin_C,-"},
    {"desiree", "Desiree", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "Map_Master_BY_Industrial1/BP_Human_F_Desiree_Skin.BP_Human_F_Desiree_Skin_C,-"},
    {"whistles", "Whistles", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Whistle_Skin.BP_Human_F_Whistle_Skin_C,-"},
    {"sable", "Sable", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Sable_Skin.BP_Human_F_Sable_Skin_C,-"},
    {"patricia", "Patricia", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Exile_Skin_Patricia.BP_Human_F_Exile_Skin_Patricia_C,-"},
    {"barnes", "Barnes", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Barnes_Skin.BP_Human_F_Barnes_Skin_C,-"},
    {"sonny", "Sonny", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "Map_Master_BY_Industrial1/BP_Human_M_Sonny_Skin.BP_Human_M_Sonny_Skin_C,-"},
    {"echo", "Echo", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Echo_Skin.BP_Human_M_Echo_Skin_C,-"},
    {"axeman", "The Axeman", 3, "/Game/Characters/AxeMan/Meshes/SKM_AxeMan.SKM_AxeMan"},
    {"casey", "Casey", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Skin_M_Casey.BP_Human_M_Skin_M_Casey_C,-"},
    {"henri", "Henri", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/Map_Master_Hub/"
     "BP_Human_M_Skin_Henri.BP_Human_M_Skin_Henri_C,-"},
    {"jb", "Jean-Baptiste", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/Map_Master_Duplex/"
     "BP_Human_M_JB_Skin.BP_Human_M_JB_Skin_C,-"},
    {"may", "May", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Skin_May.BP_Human_F_Skin_May_C,-"},
    {"georgia", "Georgia", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/Map_Master_Duplex/"
     "BP_Human_F_Skin_Georgia.BP_Human_F_Skin_Georgia_C,-"},
    {"ambre", "Ambre", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/Map_Master_Duplex/"
     "BP_Human_F_Skin_Ambre_Walker.BP_Human_F_Skin_Ambre_Walker_C,-"},
    {"delphine", "Delphine", 3, "/Game/Characters/Human_Female/Meshes/SKM_NPC_F_PreAuth_Delphine.SKM_NPC_F_PreAuth_Delphine"},
    {"corrine", "Corrine", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/"
     "BP_Human_F_Skin_Corinne.BP_Human_F_Skin_Corinne_C,-"},
    {"davon", "Davon", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Outsider_Skin_Davon.BP_Human_M_Outsider_Skin_Davon_C,-"},
    {"justin", "Justin", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Tower_Skin_Justin.BP_Human_M_Tower_Skin_Justin_C,-"},
    {"kenneth", "Kenneth", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Tower_Skin_Kenneth.BP_Human_M_Tower_Skin_Kenneth_C,-"},
    {"barclay", "Barclay", 3, "/Game/Characters/Human_Male/Meshes/SKM_NPC_M_PreAuth_Barclay.SKM_NPC_M_PreAuth_Barclay"},
    {"rubin", "Rubin", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/"
     "BP_Human_M_Skin_Exile_Rubin_RingQuest.BP_Human_M_Skin_Exile_Rubin_RingQuest_C,-"},
    {"horace", "Horace", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/Map_Master_GD_MVP/"
     "BP_Human_M_MVP_Horace_Skin.BP_Human_M_MVP_Horace_Skin_C,-"},
    {"anthony", "Anthony", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/Map_Master_GD_MVP/"
     "BP_Human_M_MVP_Anthony_Skin.BP_Human_M_MVP_Anthony_Skin_C,-"},
    {"jeff", "Jeff", 3,
     "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Male/Skins/Map_Master_GD_MVP/"
     "BP_Human_M_MVP_Jeff_Skin.BP_Human_M_MVP_Jeff_Skin_C,-"},
};

#define AV_N 57
#define AV_HERO "skin:/Game/Blueprints/Prologue/NPC/BP_CharacterBase_Prologue.BP_CharacterBase_Prologue_C,-,-"

#define AV_HEROINE                                                                                                                         \
    "skin:/Game/Blueprints/Characters/BP_DialogueCharacter.BP_DialogueCharacter_C,/Game/Characters/Human_Female/Skins/Map_Master_GD_MVP/"  \
    "BP_Human_F_Skin_MVP_03.BP_Human_F_Skin_MVP_03_C,-"
