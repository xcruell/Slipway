#pragma once

#include "Slipway.Core/Language/Phrase.h"

namespace slipway
{

// Everything Slipway itself shows to the user. Every language has a file with one of these.
struct Texts
{
    // Window and dialogs
    Phrase<> minimize;
    Phrase<> maximize;
    Phrase<> restore;
    Phrase<> close;
    Phrase<> cancel;

    // Errors
    Phrase<1> errorOccurred;
    Phrase<1> logFile;
    Phrase<1> logFailed;
    Phrase<> unknownError;
    Phrase<> accessDenied;
    Phrase<> notFound;
    Phrase<> inUse;
    Phrase<> driveUnavailable;
    Phrase<> notAFolder;
    Phrase<> invalidPath;
    Phrase<> invalidName;
    Phrase<> alreadyExists;
    Phrase<> intoItself;
    Phrase<> diskFull;
    Phrase<> damaged;
    Phrase<> cancelled;
    Phrase<> noConnection;
    Phrase<> unexpectedReply;
    Phrase<1> windowsError;

    // Settings
    Phrase<> settingsNotRead;
    Phrase<> settingsNotSaved;

    // Appearance
    Phrase<> solidTheme;
    Phrase<> glassTheme;

    // Controls and keys
    Phrase<> quickActions;
    Phrase<> controlKey;
    Phrase<> shiftKey;
    Phrase<> altKey;
    Phrase<> deleteKey;
    Phrase<> enterKey;
    Phrase<> leftKey;
    Phrase<> rightKey;
    Phrase<> upKey;
    Phrase<> homeKey;
    Phrase<> backspaceKey;
    Phrase<> plusKey;
    Phrase<> minusKey;
    Phrase<> commaKey;
    Phrase<> splitView;
    Phrase<> doubleClickResets;

    // Files
    Phrase<> pictures;

    // Settings and updates
    Phrase<> settings;
    Phrase<> colorStyle;
    Phrase<> theme;
    Phrase<> glassHint;
    Phrase<> glassClarity;
    Phrase<> glassBlur;
    Phrase<> clearGlassHint;
    Phrase<> mode;
    Phrase<> light;
    Phrase<> dark;
    Phrase<> language;
    Phrase<> languageLikeWindows;
    Phrase<> languageHint;
    Phrase<> scrolling;
    Phrase<> scrollSpeed;
    Phrase<> updates;
    Phrase<1> about;
    Phrase<2> license;
    Phrase<> openLicenses;
    Phrase<1> madeBy;
    Phrase<1> madeWith;
    Phrase<> customStyle;
    Phrase<> customColorsHint;
    Phrase<> primaryColor;
    Phrase<> secondAccentColor;
    Phrase<> secondaryColor;
    Phrase<> textColor;
    Phrase<> subtextColor;
    Phrase<> lowContrast;
    Phrase<> resetColors;
    Phrase<> backgroundImage;
    Phrase<> noImage;
    Phrase<> chooseImage;
    Phrase<> removeImage;
    Phrase<> imageOpacity;
    Phrase<> imageArea;
    Phrase<> wholeWindow;
    Phrase<> onlyContent;
    Phrase<> randomStyle;
    Phrase<1> updateNotSearched;
    Phrase<> updateSearching;
    Phrase<> updateNothingPublished;
    Phrase<> updateUpToDate;
    Phrase<2> updateFound;
    Phrase<3> updateFoundSelfBuilt;
    Phrase<2> updateDownloading;
    Phrase<3> updateDownloaded;
    Phrase<1> updateBlocked;
    Phrase<1> updateInstalling;
    Phrase<> download;
    Phrase<> installAndRestart;
    Phrase<> searchForUpdates;
    Phrase<> oldVersionKept;
    Phrase<1> oldFilesRemain;
    Phrase<1> oldFilesNotPutBack;

    // Settings and updates
    Phrase<> appearance;
    Phrase<> mouseAndKeyboard;
    Phrase<> shortcuts;
};

extern const Texts English;
extern const Texts German;
extern const Texts Spanish;
extern const Texts French;
extern const Texts Italian;
extern const Texts Portuguese;
extern const Texts Russian;
extern const Texts Chinese;
extern const Texts Japanese;
extern const Texts Korean;

} // namespace slipway
