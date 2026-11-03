#pragma once

// Undocumented SteamVR interface, not in openvr.h
//RE'd do not change order, as we are calling based on vtable position.
namespace vr
{
class IVRChaperoneInternal
{
public:
    virtual void Reserved00() = 0;
    virtual void Reserved01() = 0;
    virtual void Reserved02() = 0;
    virtual void Reserved03() = 0;
    virtual void Reserved04() = 0;
    virtual void Reserved05() = 0;
    virtual void Reserved06() = 0;
    virtual void Reserved07() = 0;
    virtual void Reserved08() = 0;
    virtual void Reserved09() = 0;
    virtual void Reserved10() = 0;
    virtual void Reserved11() = 0;
    virtual void Reserved12() = 0;
    virtual void Reserved13() = 0;
    virtual void Reserved14() = 0;
    virtual void Reserved15() = 0;
    virtual void Reserved16() = 0;
    virtual void Reserved17() = 0;
    // Slot 18. Writes /chaperone/room_setup/transform, which CommitFloorHeight
    // needs to read.
    virtual void SetUpRoomSetupTransform() = 0;
};

static const char* const IVRChaperoneInternal_Version
    = "IVRChaperoneInternal_XXX";
} // namespace vr
