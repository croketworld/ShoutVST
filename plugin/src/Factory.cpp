#include "Controller.h"
#include "PluginIds.h"
#include "Processor.h"

#include <public.sdk/source/main/pluginfactory.h>

using namespace Steinberg;

BEGIN_FACTORY_DEF("CroketWorld", crkwshout::plugin::sourceCodeUrl, "")

DEF_CLASS2(INLINE_UID_FROM_FUID(crkwshout::plugin::processorId), PClassInfo::kManyInstances, kVstAudioEffectClass, "CrkwShout",
    Vst::kDistributable, "Fx|Tools", CRKWSHOUT_VERSION, kVstVersionString, crkwshout::plugin::Processor::create)

DEF_CLASS2(INLINE_UID_FROM_FUID(crkwshout::plugin::controllerId), PClassInfo::kManyInstances, kVstComponentControllerClass,
    "CrkwShout Controller", 0, "", CRKWSHOUT_VERSION, kVstVersionString, crkwshout::plugin::Controller::create)

END_FACTORY