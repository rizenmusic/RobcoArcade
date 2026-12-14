#include "Runtime.h"

namespace sth {

std::mt19937 rng{std::random_device{}()};

std::size_t Random(std::size_t count)
{
    return std::uniform_int_distribution<std::size_t>(0, count - 1)(rng);
}

const TileValue* FindValue(const Tile* tile, Trait trait)
{
    const auto values = Read<const TileValue* const*>(tile, 0x14);
    unsigned first = 0;
    unsigned last = Read<unsigned>(tile, 0x18);
    while (first < last) {
        const unsigned middle = first + (last - first) / 2;
        if (values[middle]->id == trait) return values[middle];
        if (values[middle]->id < trait) {
            first = middle + 1;
        } else {
            last = middle;
        }
    }
    return nullptr;
}

float GetFloat(const Tile* tile, Trait trait)
{
    const auto value = FindValue(tile, trait);
    return value ? value->number : 0.0f;
}

std::string_view GetString(const Tile* tile)
{
    const auto value = FindValue(tile, kString);
    return value && value->string ? value->string : "";
}

const Tile* FindRowText(const Tile* row)
{
    for (auto child = Read<const ListNode<const Tile*>*>(row, 0x04); child; child = child->next) {
        const auto text = child->value;
        const char* name = text ? Read<const char*>(text, 0x20) : nullptr;
        if (name && std::strcmp(name, "hacking_password_file_row") == 0) return text;
    }
    return nullptr;
}

float ActorValue(unsigned actorValue)
{
    const auto player = *reinterpret_cast<const std::byte* const*>(kPlayer);
    if (!player) return 0.0f;
    using Get = float (__thiscall*)(const void*, unsigned);
    return reinterpret_cast<Get>(kGetClampedActorFloatValue)(
        player + kPlayerActorValueOwnerOffset, actorValue);
}

const void* At(const void* object, std::size_t offset)
{
    return static_cast<const std::byte*>(object) + offset;
}

// A string game setting: the value follows the vtable.
const char* SettingText(std::uintptr_t setting)
{
    const auto text = Read<const char*>(reinterpret_cast<const void*>(setting), 4);
    return text ? text : "";
}

std::string_view EntryText(const Menu* menu)
{
    const auto text = Read<const char*>(menu, kEntryTextOffset);
    return text ? text : "";
}

void PlaySound(const Menu* menu, unsigned sound)
{
    CallThis<bool>(kSoundPlay, At(menu, kSoundsOffset + sound * 12), false);
}

void PlayFormSound(std::uint32_t formId, float volume, int staticAtten)
{
    PlayArcadeSound(formId, volume, staticAtten, 1.f);
}

void PlayArcadeSound(std::uint32_t formId, float volume, int staticAtten, float pitch)
{
    if (!formId || volume <= 0.0f) return;
    const auto audio = *reinterpret_cast<void* const*>(kAudio);
    if (!audio) return;
    auto handle = CallThis<SoundHandle>(kAudioGetHandleByFormId, audio, formId, kSoundFlagsUiOneShot);
    if (!handle.Valid()) return;
    if (staticAtten >= 0) {
        CallThis<bool>(kSoundSetStaticAttenuation, &handle, static_cast<std::uint16_t>(staticAtten));
    }
    if (volume < 0.999f || volume > 1.001f) {
        CallThis<bool>(kSoundSetVolume, &handle, volume);
    }
    if (pitch != 1.f) CallThis<bool>(kSoundSetModFrequency, &handle, pitch);
    CallThis<bool>(kSoundPlay, &handle, false);
}

void StopLoopSound(SoundHandle& handle)
{
    if (!handle.Valid()) return;
    CallThis<bool>(kSoundStop, &handle);
    CallThis<bool>(kSoundRelease, &handle);
    handle = {};
}

void StartLoopSound(SoundHandle& handle, std::uint32_t formId, float volume)
{
    StopLoopSound(handle);
    if (!formId || volume <= 0.0f) return;
    const auto audio = *reinterpret_cast<void* const*>(kAudio);
    if (!audio) return;
    handle = CallThis<SoundHandle>(kAudioGetHandleByFormId, audio, formId, kSoundFlagsUiLoop);
    if (!handle.Valid()) return;
    if (volume < 0.999f || volume > 1.001f) {
        CallThis<bool>(kSoundSetVolume, &handle, volume);
    }
    CallThis<bool>(kSoundPlay, &handle, true);
}

void SetFloat(const Tile* tile, Trait trait, float value)
{
    CallThis<void>(kTileSetFloat, tile, static_cast<unsigned>(trait), value, true);
}

} // namespace sth
