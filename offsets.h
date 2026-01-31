#pragma once
#include <windows.h>
#define UWORLD                         0x178685D8 //
#define GNAMES                         0x17A50D00 // 
#define ACKNOWLEDGED_PAWN              0x358 //
#define PLAYER_CONTROLLER              0x30 //
#define LOCAL_PLAYERS                  0x38 //
#define PLAYER_STATE                   0x2d0 //
#define GAME_INSTANCE                  0x248 //
#define GAME_STATE                     0x1D0 //
#define PLAYER_ARRAY                   0x2c8 //
#define ROOT_COMPONENT                 0x1b0 //
#define CURRENT_VEHICLE                0x2C58 
#define RELATIVE_LOCATION              0x140 //
#define RELATIVE_ROTATION              0x158 //
#define PAWN_PRIVATE                   0x328   //
#define MESH                           0x330 //
#define TEAM_INDEX                     0x11B1 //
#define B_IS_DYING                     0x728 // 
#define B_IS_DBNO                      0x841 //
#define BONE_ARRAY                     0x5F0 //
#define COMPONENT_TO_WORLD             0x1E0 //
#define LAST_SUBMIT_TIME_ON_SCREEN     0x328 
#define CURRENT_WEAPON                 0x990 //
#define WEAPON_DATA                    0x5a0 // 0x5a0
#define AMMO_COUNT                     0x14FC //0x147c or 0x14FC
#define ITEM_NAME                      0xB0 
#define PRIMARY_PICKUP_ITEM_ENTRY      0x3A8 
#define TIER                           0xA2 
#define COLOR                          0xA2 
#define HABANERO_COMPONENT             0x948 //
#define USERNAME_COMPONENT             0xA00 //0xA08 TRY OLD AFTER 
#define PLATFORM                       0x440 //
#define TARGETED_FORT_PAWN             0x1830 //
#define KILL_SCORE                     0x11C8 //
#define RANKED_PROGRESS                0xD8 //
#define CAMERA_LOCATION                0x180 //
#define CAMERA_ROTATION                0x190  //
#define PLAYER_FOV                     0x3B4 
#define WORLD_TIME_SECONDS             0x190 // 
#define ACTORS                         0x1b0 //0x48 old 
#define PROJECTILE_SPEED               0x24AC // 
#define PROJECTILE_GRAVITY             0x24B0 //
#define CAMERA_MANAGER                 0x360 //try 368 after if this not work
#define PLAYERCAMERAMANAGER            0x368 //old 360  
#define DEFAULTFOV                     0x2C4 
#define BASEFOV                        0x710 
#define NetConnection                  0x528 
#define RotationInput (NetConnection + 0x8)

template< typename t >

class TArray
{
public:
    TArray() : tData(), iCount(), iMaxCount() {}
    TArray(t* data, int count, int max_count) :
        tData(tData), iCount(iCount), iMaxCount(iMaxCount) {
    }

public:
    auto Get(int idx) -> t
    {
        return Kernel->read< t >(reinterpret_cast<__int64>(this->tData) + (idx * sizeof(t)));
    }

    auto Size() -> std::uint32_t
    {
        return this->iCount;
    }

    bool IsValid()
    {
        return this->iCount != 0;
    }

    t* tData;
    int iCount;
    int iMaxCount;
    std::uintptr_t Array;
    std::uint32_t Count;
    std::uint32_t MaxCount;

    t Get(std::uint32_t Index) const {
        if (Index >= Count) {
            return t();
        }
        return Kernel->read<t>(Array + (Index * sizeof(t)));
    }

    t operator[](std::uint32_t Index) const {
        return Get(Index);
    }

    std::uint32_t size() const {
        return Count;
    }

    bool isValid() const {
        return Array && Count <= MaxCount && MaxCount <= 1000000;
    }

    std::uintptr_t getAddress() const {
        return Array;
    }
};
template<class T>
class FArray
{
public:
    int getLength() const
    {
        return count;
    }

    int getIdentifier()
    {
        return data * count * max;
    }

    bool isValid() const
    {
        if (count > max)
            return false;
        if (!data)
            return false;
        return true;
    }

    uint64_t getAddress() const
    {
        return data;
    }

    T operator [](size_t idx) const
    {
        return Kernel->read<T>(data + sizeof(T) * idx);
    }

protected:
    uint64_t data;
    uint64_t count;
    uint64_t max;
};
