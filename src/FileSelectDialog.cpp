#include "FileSelectDialog.h"

#include <windows.h>
#include <commdlg.h>

namespace SoundEffects
{

    std::wstring FileDialog::OpenAudioFile()
    {
        wchar_t filename[MAX_PATH]{};

        OPENFILENAMEW ofn{};
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFile = filename;
        ofn.nMaxFile = MAX_PATH;

        ofn.lpstrFilter =
            L"Audio Files (*.mp3;*.wav;*.ogg)\0*.mp3;*.wav;*.ogg\0"
            L"All Files (*.*)\0*.*\0";

        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;

        if (GetOpenFileNameW(&ofn))
        {
            return filename;
        }

        return {};
    }

}