#pragma once

struct FAtlasCharacter {
    const TCHAR* Name;
    const TCHAR* ShortName;
    const TCHAR* Portrait;
    const TCHAR* Mesh;
    const TCHAR* Animation;
};
inline constexpr FAtlasCharacter BallStoryWolf{TEXT("Jovem Lobo"),TEXT("Lobo"),TEXT("CHAR_FELIPE_JOVEM"),
    TEXT("/Game/Characters/Lobo/Jovem/SK_LoboJovem.SK_LoboJovem"),TEXT("")};
inline constexpr const TCHAR* BallStoryWolfRun=TEXT("/Game/Characters/Lobo/Jovem/AN_LoboJovem_Run.AN_LoboJovem_Run");
inline constexpr FAtlasCharacter AtlasCharacters[]={
    {TEXT("Felipe / Lobo"),TEXT("Felipe"),TEXT("FELIPE"),
     TEXT("/Game/Characters/Lobo/Base/SK_Lobo_Base.SK_Lobo_Base"),TEXT("/Game/Characters/Lobo/Base/AN_Lobo_Base.AN_Lobo_Base")},
    {TEXT("Gib / Filhote"),TEXT("Gib"),TEXT("CHAR_FILHOTE"),
     TEXT("/Game/Characters/Elenco/GibV02/SK_GibV02.SK_GibV02"),TEXT("/Game/Characters/Elenco/GibV02/GibV02Pose_MM_Idle.GibV02Pose_MM_Idle")},
    {TEXT("Igor / Dálmata"),TEXT("Igor"),TEXT("CHAR_DALMATIAN"),
     TEXT("/Game/Characters/Elenco/Igor/SK_Igor.SK_Igor"),TEXT("/Game/Characters/Elenco/Igor/AN_Igor.AN_Igor")},
    {TEXT("Michel / Tigre Branco"),TEXT("Michel"),TEXT("CHAR_MICHEL"),
     TEXT("/Game/Characters/Elenco/Michel/SK_Michel.SK_Michel"),TEXT("/Game/Characters/Elenco/Michel/AN_Michel.AN_Michel")},
    {TEXT("Jackky"),TEXT("Jackky"),TEXT(""),
     TEXT("/Game/Characters/Elenco/Jackky/SK_Jackky.SK_Jackky"),TEXT("/Game/Characters/Elenco/Jackky/JackkyPose_MM_Idle.JackkyPose_MM_Idle")},
};
