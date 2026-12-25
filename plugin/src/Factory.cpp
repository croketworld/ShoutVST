#include "Controller.h"
#include "PluginIds.h"
#include "Processor.h"

#include <public.sdk/source/main/pluginfactory.h>

using namespace Steinberg;

BEGIN_FACTORY_DEF("CroketWorld", shoutvst::plugin::sourceCodeUrl, "")

DEF_CLASS2(INLINE_UID_FROM_FUID(shoutvst::plugin::processorId), PClassInfo::kManyInstances, kVstAudioEffectClass, "ShoutVST",
    Vst::kDistributable, "Fx|Tools", SHOUTVST_VERSION, kVstVersionString, shoutvst::plugin::Processor::create)

DEF_CLASS2(INLINE_UID_FROM_FUID(shoutvst::plugin::controllerId), PClassInfo::kManyInstances, kVstComponentControllerClass,
    "ShoutVST Controller", 0, "", SHOUTVST_VERSION, kVstVersionString, shoutvst::plugin::Controller::create)

END_FACTORY