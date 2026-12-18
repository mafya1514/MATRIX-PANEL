#pragma once
// ============================================================================
//  PANEL SOUND - sons de l'interface
//
//    PlayOpen()      -> Insert : ouverture du panneau
//    PlayClose()     -> Insert : masquage du panneau
//    PlayClick()     -> activation d'un element (checkbox / slider / bouton)
//    PlayAuthError() -> user ou pass incorrect
//
//  Chaque son a DEUX sources, dans l'ordre de priorite :
//    1) "<nom>.wav" pose A COTE de la DLL  -> changer un son sans recompiler
//    2) le WAV embarque dans la DLL (resources.rc -> assets\*.wav)
//
//  PlaySound() est appele en mode ASYNCHRONE : il ne bloque jamais la
//  boucle de rendu (pas de stall / pas de lag ajoute).
// ============================================================================
#include <Windows.h>
#include <mmsystem.h>
#include <string>
#include <resource.h>

#pragma comment(lib, "winmm.lib")

namespace PanelSound {

    // Dossier dans lequel se trouve la DLL (idem GetConfigPath de Globals.hpp)
    inline std::string ModuleFolder()
    {
        char path[MAX_PATH]{};
        HMODULE module = nullptr;
        if (GetModuleHandleExA(
                GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                (LPCSTR)&ModuleFolder, &module) && module &&
            GetModuleFileNameA(module, path, MAX_PATH))
        {
            std::string full(path);
            const size_t slash = full.find_last_of("\\/");
            if (slash != std::string::npos)
                return full.substr(0, slash + 1);
        }
        return std::string();
    }

    // Joue un son : fichier externe d'abord, sinon ressource embarquee.
    //  - externalName : nom du fichier attendu a cote de la DLL
    //  - resourceId   : IDR_* defini dans resource.h (type RCDATA)
    inline void Play(const char* externalName, int resourceId)
    {
        // --- 1) Fichier externe (priorite) -------------------------------
        if (externalName && *externalName)
        {
            static std::string folder = ModuleFolder();
            if (!folder.empty())
            {
                const std::string path = folder + externalName;
                if (GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES)
                {
                    PlaySoundA(path.c_str(), nullptr,
                               SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
                    return;
                }
            }
        }

        // --- 2) Son embarque dans la DLL --------------------------------
        // (memoire de la ressource : valide tant que la DLL est chargee)
        static const void* embedded = nullptr;
        static DWORD        embeddedSize = 0;
        static int          embeddedId = 0;

        if (embeddedId != resourceId)
        {
            embedded     = nullptr;
            embeddedSize = 0;
            embeddedId   = resourceId;

            HMODULE module = nullptr;
            if (GetModuleHandleExA(
                    GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                    GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                    (LPCSTR)&Play, &module) && module)
            {
                HRSRC res = FindResourceA(module,
                                          MAKEINTRESOURCEA(resourceId),
                                          (LPCSTR)RT_RCDATA);   // ANSI : FindResourceA
                if (res)
                {
                    HGLOBAL global = LoadResource(module, res);
                    if (global)
                    {
                        const void* data = LockResource(global);
                        const DWORD size = SizeofResource(module, res);
                        if (data && size)
                        {
                            embedded     = data;
                            embeddedSize = size;
                        }
                    }
                }
            }
        }

        if (embedded && embeddedSize)
        {
            // SND_MEMORY : PlaySound lit directement les octets embarques.
            PlaySoundA((LPCSTR)embedded, nullptr,
                       SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
        }
    }

    // Insert -> ouverture du panneau
    inline void PlayOpen()      { Play("sfx_open.wav",  IDR_PANEL_OPEN); }

    // Insert -> masquage du panneau
    inline void PlayClose()     { Play("sfx_close.wav", IDR_PANEL_CLOSE); }

    // activation d'un element du panneau (checkbox, slider, bouton, tab...)
    // Anti-double : NavButton (sidebar, ui.cpp) et le check generique
    // (main.cpp) peuvent declencher le MEME clic dans la MEME frame ->
    // on ne joue qu'une seule fois (deux clics legitimes sont toujours
    // eloignes de bien plus d'une frame).
    inline void PlayClick()
    {
        static ULONGLONG lastMs = 0;
        const ULONGLONG now = GetTickCount64();
        if (now == lastMs) return;
        lastMs = now;
        Play("sfx_click.wav", IDR_PANEL_CLICK);
    }

    // user / pass incorrect
    inline void PlayAuthError() { Play("sfx_error.wav", IDR_AUTH_ERROR); }

} // namespace PanelSound
