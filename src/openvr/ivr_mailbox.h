#pragma once

#include <cstdint>

// Undocumented SteamVR interface, not in openvr.h. The slot order and arguments
// come from reverse engineering vrclient_x64.dll, the method names are guesses.
// Do not reorder the methods: they are called by vtable slot.
namespace vr
{
typedef uint64_t VRMailboxHandle_t;

enum EVRMailboxError : int32_t
{
    VRMailboxError_None = 0,
    VRMailboxError_NoMessage = 1,
    VRMailboxError_BufferTooSmall = 2,
    VRMailboxError_InvalidHandle = 3,
    VRMailboxError_InvalidParameter = 4,
    VRMailboxError_IPCFailed = 6,
};

class IVRMailbox
{
public:
    virtual EVRMailboxError RegisterMailbox( const char* pchName,
                                             VRMailboxHandle_t* pHandle,
                                             char* pchActualName,
                                             uint32_t unActualNameSize )
        = 0;
    virtual EVRMailboxError UndoRegisterMailbox( VRMailboxHandle_t hMailbox )
        = 0;
    // hFrom may be 0
    virtual EVRMailboxError DeliverMessage( VRMailboxHandle_t hFrom,
                                            const char* pchRecipient,
                                            const char* pchMessage )
        = 0;
    virtual EVRMailboxError CheckForMessage( VRMailboxHandle_t hMailbox,
                                             char* pchBuffer,
                                             uint32_t unBufferSize,
                                             uint32_t* punRequiredSize )
        = 0;
};

static const char* const IVRMailbox_Version = "IVRMailbox_002";
} // namespace vr
