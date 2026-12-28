#pragma once

struct FAtlasCharacter {
    const TCHAR* Name;
    const TCHAR* ShortName;
    const TCHAR* Portrait;
    const TCHAR* Mesh;
    const TCHAR* Animation;
    const TCHAR* GalleryAnimation=nullptr;
    const TCHAR* AlternateGesture=TEXT("");
    const TCHAR* StaticPreview=TEXT("");
    const TCHAR* VariantLabel=TEXT("");
    int32 GalleryOrder=0;
    float GalleryYaw=0.f;
};
inline constexpr FAtlasCharacter BallStoryWolf{TEXT("Jovem Lobo"),TEXT("Lobo"),TEXT("CHAR_FELIPE_JOVEM"),
    TEXT("/Game/Characters/Lobo/Jovem/SK_LoboJovem.SK_LoboJovem"),TEXT("")};
#if WITH_EDITOR
inline constexpr const TCHAR* BallStoryWolfRun=TEXT("/Game/Characters/Lobo/Jovem/AN_LoboJovem_Run_Ombro.AN_LoboJovem_Run_Ombro");
#else
inline constexpr const TCHAR* BallStoryWolfRun=TEXT("/Game/Characters/Lobo/Jovem/AN_LoboJovem_Run.AN_LoboJovem_Run");
#endif
inline constexpr FAtlasCharacter AtlasCharacters[]={
    {TEXT("Felipe / Lobo"),TEXT("Felipe"),TEXT("FELIPE"),
     TEXT("/Game/Characters/Lobo/Base/SK_Lobo_Base.SK_Lobo_Base"),TEXT("/Game/Characters/Lobo/Base/AN_Lobo_Base.AN_Lobo_Base"),nullptr,TEXT(""),TEXT(""),TEXT("Adulto"),0},
    {TEXT("Gib / Filhote"),TEXT("Gib"),TEXT("CHAR_FILHOTE"),
     TEXT("/Game/Characters/Elenco/GibV02/SK_GibV02.SK_GibV02"),TEXT("/Game/Characters/Elenco/GibV02/GibV02Pose_MM_Idle.GibV02Pose_MM_Idle"),
     TEXT("/Game/Characters/Elenco/GibV02/AN_GibV02_Run.AN_GibV02_Run"),TEXT(""),TEXT(""),TEXT("V2"),1,180.f},
    {TEXT("Igor / Dálmata"),TEXT("Igor"),TEXT("CHAR_DALMATIAN"),
     TEXT("/Game/Characters/Elenco/Igor/SK_Igor.SK_Igor"),TEXT("/Game/Characters/Elenco/Igor/AN_Igor.AN_Igor"),nullptr,TEXT(""),TEXT(""),TEXT("Dálmata")},
    {TEXT("Michel / Tigre Branco"),TEXT("Michel"),TEXT("CHAR_MICHEL"),
     TEXT("/Game/Characters/Elenco/Michel/SK_Michel.SK_Michel"),TEXT("/Game/Characters/Elenco/Michel/AN_Michel.AN_Michel")},
    {TEXT("Jackky"),TEXT("Jackky"),TEXT("CHAR_JACKKY"),
     TEXT("/Game/Characters/Elenco/JackkySmart/SK_JackkySmart.SK_JackkySmart"),
     TEXT("/Game/Characters/Elenco/Movimentos/AN_Jackky_Agree.AN_Jackky_Agree"),nullptr,
     TEXT("/Game/Characters/Elenco/Movimentos/AN_Jackky_Bow.AN_Jackky_Bow"),TEXT(""),TEXT("Smart"),1,180.f},
};

struct FAtlasVariant {
    int32 Family;
    FAtlasCharacter Appearance;
};
inline constexpr FAtlasVariant AtlasVariants[]={
    {0,{TEXT("Jovem Lobo"),TEXT("Jovem"),TEXT(""),BallStoryWolf.Mesh,BallStoryWolfRun,nullptr,TEXT(""),TEXT(""),TEXT("Jovem"),1,180.f}},
    {1,{TEXT("Gib / Filhote · Original"),TEXT("Original"),TEXT(""),
        TEXT("/Game/Characters/Elenco/Gib/SK_Gib.SK_Gib"),TEXT("/Game/Characters/Elenco/Gib/AN_Gib.AN_Gib"),nullptr,TEXT(""),TEXT(""),TEXT("Original")}},
    {2,{TEXT("Igor · Mestiço v02"),TEXT("Mestiço v02"),TEXT(""),
        TEXT("/Game/Characters/Elenco/IgorMestico/SK_IgorLivre.SK_IgorLivre"),TEXT(""),
        TEXT("/Game/Characters/Elenco/IgorMestico/AN_Igor_Saudacao.AN_Igor_Saudacao"),TEXT(""),TEXT(""),TEXT("Mestiço v02"),1,180.f}},
    {4,{TEXT("Jackky · Original"),TEXT("Original"),TEXT(""),
        TEXT("/Game/Characters/Elenco/Jackky/SK_Jackky.SK_Jackky"),TEXT(""),nullptr,TEXT(""),TEXT(""),TEXT("Original"),0,180.f}},
    {4,{TEXT("Jackky · Referência HD"),TEXT("Referência HD"),TEXT(""),TEXT(""),TEXT(""),nullptr,TEXT(""),
        TEXT("/Game/UI/T_Atlas_Jackky_HD.T_Atlas_Jackky_HD"),TEXT("Referência HD"),2}},
};
