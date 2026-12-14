#include "src/Runtime.h"

namespace sth {

void OnMessage(NVSEMessagingInterface::Message* message)
{
    if (message->type == NVSEMessagingInterface::kMessage_DeferredInit) InstallClickHook();
    if (message->type == NVSEMessagingInterface::kMessage_MainGameLoop) Update();
}

}

extern "C" {

__declspec(dllexport) bool NVSEPlugin_Query(const NVSEInterface* nvse, PluginInfo* info)
{
    info->infoVersion = PluginInfo::kInfoVersion;
    info->name = sth::kPluginName;
    info->version = 34;
    return !nvse->isEditor && nvse->runtimeVersion == RUNTIME_VERSION_1_4_0_525 &&
           nvse->nvseVersion >= 6;
}

__declspec(dllexport) bool NVSEPlugin_Load(const NVSEInterface* nvse)
{
    sth::LoadConfig();
    const auto messaging =
        static_cast<NVSEMessagingInterface*>(nvse->QueryInterface(kInterface_Messaging));
    return messaging && messaging->version >= 4 &&
           messaging->RegisterListener(nvse->GetPluginHandle(), "NVSE", sth::OnMessage);
}

}
