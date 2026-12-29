#include "Slipway.Core/Domain/FileError.h"

#include <format>
#include <utility>

#include <Windows.h>
#include <winhttp.h>
#include <sherrors.h>
#include <wil/result.h>

#include "Slipway.Core/Language/Language.h"

namespace slipway
{

namespace
{

FileErrorKind KindOf(unsigned long code)
{
    switch (code)
    {
    case ERROR_ACCESS_DENIED:
    case ERROR_LOGON_FAILURE:
    case ERROR_BAD_USERNAME:
    case ERROR_INVALID_PASSWORD:
    case ERROR_PRIVILEGE_NOT_HELD:
        return FileErrorKind::AccessDenied;
    case ERROR_FILE_NOT_FOUND:
    case ERROR_PATH_NOT_FOUND:
        return FileErrorKind::NotFound;
    case ERROR_SHARING_VIOLATION:
    case ERROR_LOCK_VIOLATION:
    case ERROR_OPEN_FILES:
    case ERROR_DEVICE_IN_USE:
        return FileErrorKind::InUse;
    case ERROR_NOT_READY:
    case ERROR_INVALID_DRIVE:
    case ERROR_BAD_NETPATH:
    case RPC_S_SERVER_UNAVAILABLE:
    case ERROR_BAD_NET_NAME:
    case ERROR_NO_NET_OR_BAD_PATH:
    case ERROR_NETNAME_DELETED:
    case ERROR_NETWORK_UNREACHABLE:
    case ERROR_HOST_UNREACHABLE:
    case ERROR_SEM_TIMEOUT:
    case ERROR_DEVICE_NOT_CONNECTED:
        return FileErrorKind::Unavailable;
    case ERROR_DIRECTORY:
        return FileErrorKind::NotAFolder;
    case ERROR_ALREADY_EXISTS:
    case ERROR_FILE_EXISTS:
        return FileErrorKind::AlreadyExists;
    case ERROR_DISK_FULL:
    case ERROR_HANDLE_DISK_FULL:
        return FileErrorKind::DiskFull;
    case ERROR_INVALID_NAME:
    case ERROR_BAD_PATHNAME:
        return FileErrorKind::InvalidPath;
    case ERROR_FILE_CORRUPT:
        return FileErrorKind::Damaged;
    case ERROR_FILE_ENCRYPTED:
        return FileErrorKind::Protected;
    case ERROR_UNSUPPORTED_COMPRESSION:
        return FileErrorKind::Unsupported;
    case ERROR_CANCELLED:
        return FileErrorKind::Cancelled;
    case ERROR_WINHTTP_CANNOT_CONNECT:
    case ERROR_WINHTTP_CONNECTION_ERROR:
    case ERROR_WINHTTP_NAME_NOT_RESOLVED:
    case ERROR_WINHTTP_SECURE_FAILURE:
    case ERROR_WINHTTP_TIMEOUT:
        return FileErrorKind::NoConnection;
    case ERROR_WINHTTP_INVALID_SERVER_RESPONSE:
        return FileErrorKind::UnexpectedReply;
    default:
        return FileErrorKind::Other;
    }
}

// The shell has its own codes for copying, moving, renaming and deleting.
FileErrorKind KindOfCopyEngineError(long result)
{
    switch (result)
    {
    case COPYENGINE_E_ACCESS_DENIED_SRC:
    case COPYENGINE_E_ACCESS_DENIED_DEST:
        return FileErrorKind::AccessDenied;
    case COPYENGINE_E_SHARING_VIOLATION_SRC:
    case COPYENGINE_E_SHARING_VIOLATION_DEST:
        return FileErrorKind::InUse;
    case COPYENGINE_E_PATH_NOT_FOUND_SRC:
    case COPYENGINE_E_PATH_NOT_FOUND_DEST:
        return FileErrorKind::NotFound;
    case COPYENGINE_E_DISK_FULL:
    case COPYENGINE_E_DISK_FULL_CLEAN:
        return FileErrorKind::DiskFull;
    case COPYENGINE_E_DEST_SUBTREE:
    case COPYENGINE_E_DEST_SAME_TREE:
        return FileErrorKind::IntoItself;
    default:
        return FileErrorKind::Other;
    }
}

} // namespace

FileError FileError::FromWin32(unsigned long code, std::wstring path)
{
    return {KindOf(code), code, std::move(path)};
}

FileError FileError::FromHresult(long result, std::wstring path)
{
    if (HRESULT_FACILITY(result) == FACILITY_WIN32)
    {
        return FromWin32(HRESULT_CODE(result), std::move(path));
    }
    return {KindOfCopyEngineError(result), static_cast<unsigned long>(result), std::move(path)};
}

std::wstring FileError::Message() const
{
    const Texts& texts = CurrentTexts();
    switch (kind)
    {
    case FileErrorKind::AccessDenied:
        return texts.accessDenied();
    case FileErrorKind::NotFound:
        return texts.notFound();
    case FileErrorKind::InUse:
        return texts.inUse();
    case FileErrorKind::Unavailable:
        return texts.driveUnavailable();
    case FileErrorKind::NotAFolder:
        return texts.notAFolder();
    case FileErrorKind::InvalidPath:
        return texts.invalidPath();
    case FileErrorKind::InvalidName:
        return texts.invalidName();
    case FileErrorKind::AlreadyExists:
        return texts.alreadyExists();
    case FileErrorKind::IntoItself:
        return texts.intoItself();
    case FileErrorKind::DiskFull:
        return texts.diskFull();
    case FileErrorKind::Damaged:
        return texts.damaged();
    case FileErrorKind::Protected:
        return texts.isProtected();
    case FileErrorKind::Unsupported:
        return texts.isUnsupported();
    case FileErrorKind::Cancelled:
        return texts.cancelled();
    case FileErrorKind::NoConnection:
        return texts.noConnection();
    case FileErrorKind::UnexpectedReply:
        return texts.unexpectedReply();
    case FileErrorKind::Other:
        return texts.windowsError(std::format(L"0x{:X}", code));
    }
    FAIL_FAST();
}

} // namespace slipway
