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
    Phrase<> cancelling;
    Phrase<> pause;
    Phrase<> resume;
    Phrase<> showDetails;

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
    Phrase<> isProtected;
    Phrase<> isUnsupported;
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
    Phrase<> spaceKey;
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
    Phrase<> whatsNew;
    Phrase<2> wasUpdated;
    Phrase<1> about;
    Phrase<> license;
    Phrase<> openLicenses;
    Phrase<1> madeBy;
    Phrase<1> madeWith;
    Phrase<> aboutSlipway;
    Phrase<> credits;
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
    Phrase<> shortcutsHint;
    Phrase<> pressKeys;
    Phrase<> noShortcut;
    Phrase<2> shortcutTaken;
    Phrase<2> shortcutReserved;
    Phrase<> shortcutUnusable;
    Phrase<> resetShortcut;
    Phrase<> resetShortcuts;
    Phrase<> commandSearch;
    Phrase<> commandSearchHint;
    Phrase<> noCommandFound;
    Phrase<> newTab;
    Phrase<> closeTab;
    Phrase<2> tabGroup;
    Phrase<1> tab;
    Phrase<1> activeTab;
    Phrase<1> unsavedTab;
    Phrase<> saveChanges;
    Phrase<1> changesGetLost;
    Phrase<> save;
    Phrase<> doNotSave;
    Phrase<1> welcome;
    Phrase<> welcomeHint;
    Phrase<> letsGo;
    Phrase<> otherPrograms;
    Phrase<1> findable;
    Phrase<1> findableHint;
    Phrase<> fileTypes;
    Phrase<1> offerForFiles;
    Phrase<> offerForFilesHint;
    Phrase<> chooseStandardPrograms;
    Phrase<> background;
    Phrase<1> staysReady;
    Phrase<> staysReadyHint;
    // The name of the program, the missing file, and the file name of the launcher.
    Phrase<3> programMissing;
    Phrase<1> closeForUpdate;
    Phrase<> lookColor;
    Phrase<> lookSymbol;
    Phrase<> usualColor;
    Phrase<> ownColor;
    Phrase<> noSymbol;
    Phrase<> ownImage;
    Phrase<> resetLook;
    Phrase<> done;
    Phrase<1> notAnImage;

    // Choosing files
    Phrase<> address;
    Phrase<> up;
    Phrase<> name;
    Phrase<> modified;
    Phrase<> size;
    Phrase<> newFolder;
    Phrase<> open;
    Phrase<> loading;
    Phrase<> emptyFolder;
    Phrase<> desktop;
    Phrase<> documents;
    Phrase<> downloads;
    Phrase<> music;
    Phrase<> videos;
    Phrase<> folder;
    Phrase<> chooseFile;
    Phrase<> chooseFiles;
    Phrase<> chooseFolder;
    Phrase<> saveAs;
    Phrase<> useFolder;
    Phrase<> fileName;
    Phrase<1> nameIsTaken;
    Phrase<> replaceFile;
    Phrase<1> shownKinds;
    Phrase<> noMatchingFiles;
    Phrase<> create;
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
extern const Texts Polish;
extern const Texts Dutch;
extern const Texts Turkish;
extern const Texts Ukrainian;
extern const Texts Swedish;
extern const Texts Czech;
extern const Texts Norwegian;
extern const Texts Finnish;
extern const Texts Romanian;
extern const Texts Indonesian;
extern const Texts Vietnamese;
extern const Texts Hungarian;

} // namespace slipway
